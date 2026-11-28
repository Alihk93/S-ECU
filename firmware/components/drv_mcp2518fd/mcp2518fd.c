/*
 * MCP2518FD CAN FD controller driver. See mcp2518fd.h for the overview.
 *
 * Chip RAM layout (TXQ and TEF are switched off, so the two FIFOs own all of it):
 *   FIFO1 = TX,  8 objects x (8-byte header + 64-byte payload) =  576 bytes
 *   FIFO2 = RX, 16 objects x (8-byte header + 64-byte payload) = 1152 bytes
 *   total 1728 of 2048 bytes
 */
#include <assert.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "mcp2518fd.h"
#include "mcp2518fd_regs.h"

static const char *TAG = "mcp2518fd";

#define TX_FIFO         1
#define RX_FIFO         2
#define TX_DEPTH        8
#define RX_DEPTH        16
#define OBJ_HDR         8                       /* two 32-bit words before the payload */
#define OBJ_MAX         (OBJ_HDR + 64)
#define XFER_MAX        (2 + OBJ_MAX)           /* command header + biggest object */

struct mcp2518fd {
    spi_device_handle_t spi;
    spi_host_device_t host;
    bool bus_owned;
    SemaphoreHandle_t lock;
    QueueHandle_t rxq;
    TaskHandle_t rx_task;
    int pin_int;
    uint8_t *tx;                                /* DMA-capable scratch, XFER_MAX bytes */
    uint8_t *rx;
};

typedef struct {
    uint8_t nbrp, ntseg1, ntseg2, nsjw;         /* arbitration phase, fields hold value - 1 */
    uint8_t dbrp, dtseg1, dtseg2, dsjw;         /* data phase, fields hold value - 1 */
    uint8_t tdco;
} bit_timing_t;

/* 500 kbit/s + 2 Mbit/s, both at an 80 % sample point.
 * 40 MHz: 1 + 63 + 16 = 80 Tq (arb), 1 + 15 + 4 = 20 Tq (data).
 * 20 MHz: 1 + 31 +  8 = 40 Tq (arb), 1 +  7 + 2 = 10 Tq (data). */
static const bit_timing_t TIMING_40MHZ = { 0, 62, 15, 15,  0, 14, 3, 3,  15 };
static const bit_timing_t TIMING_20MHZ = { 0, 30,  7,  7,  0,  6, 1, 1,   7 };

static const uint8_t DLC_TO_LEN[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64 };

static int len_to_dlc(uint8_t len)
{
    for (int dlc = 0; dlc < 16; dlc++) {
        if (DLC_TO_LEN[dlc] == len) {
            return dlc;
        }
    }
    return -1;
}

static inline uint32_t get_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static inline void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* ---- SPI access. Callers hold h->lock (or own the chip, as during init). ---- */

static esp_err_t xfer(struct mcp2518fd *h, uint8_t cmd, uint16_t addr,
                      const void *wr, void *rd, size_t len)
{
    assert(len <= XFER_MAX - 2);
    h->tx[0] = (uint8_t)((cmd << 4) | ((addr >> 8) & 0x0F));
    h->tx[1] = (uint8_t)addr;
    if (wr) {
        memcpy(h->tx + 2, wr, len);
    } else {
        memset(h->tx + 2, 0, len);
    }
    spi_transaction_t t = {
        .length = (len + 2) * 8,
        .tx_buffer = h->tx,
        .rx_buffer = rd ? h->rx : NULL,
    };
    esp_err_t err = spi_device_polling_transmit(h->spi, &t);
    if (err == ESP_OK && rd) {
        memcpy(rd, h->rx + 2, len);
    }
    return err;
}

static esp_err_t write32(struct mcp2518fd *h, uint16_t addr, uint32_t v)
{
    uint8_t b[4];
    put_le32(b, v);
    return xfer(h, MCP_CMD_WRITE, addr, b, NULL, sizeof b);
}

static esp_err_t read32(struct mcp2518fd *h, uint16_t addr, uint32_t *v)
{
    uint8_t b[4];
    esp_err_t err = xfer(h, MCP_CMD_READ, addr, NULL, b, sizeof b);
    if (err == ESP_OK) {
        *v = get_le32(b);
    }
    return err;
}

static esp_err_t write8(struct mcp2518fd *h, uint16_t addr, uint8_t v)
{
    return xfer(h, MCP_CMD_WRITE, addr, &v, NULL, 1);
}

static esp_err_t read8(struct mcp2518fd *h, uint16_t addr, uint8_t *v)
{
    return xfer(h, MCP_CMD_READ, addr, NULL, v, 1);
}

/* ---- Chip setup ---- */

static esp_err_t set_mode_locked(struct mcp2518fd *h, mcp2518fd_mode_t mode)
{
    ESP_RETURN_ON_ERROR(write8(h, C1CON_B3_ADDR, (uint8_t)mode), TAG, "REQOP write");
    uint8_t b2 = 0;
    for (int i = 0; i < 50; i++) {
        ESP_RETURN_ON_ERROR(read8(h, C1CON_B2_ADDR, &b2), TAG, "OPMOD read");
        if (((b2 >> 5) & 0x7) == (uint8_t)mode) {
            return ESP_OK;
        }
        vTaskDelay(1);
    }
    ESP_LOGE(TAG, "mode %d not reached, chip still in mode %d", (int)mode, (b2 >> 5) & 0x7);
    return ESP_ERR_TIMEOUT;
}

static esp_err_t chip_setup(struct mcp2518fd *h, const bit_timing_t *bt)
{
    /* 1. Reset. The chip comes back in Configuration mode. */
    ESP_RETURN_ON_ERROR(xfer(h, MCP_CMD_RESET, 0, NULL, NULL, 0), TAG, "reset");
    vTaskDelay(pdMS_TO_TICKS(3));

    /* 2. Wait for the crystal oscillator. */
    uint32_t osc = 0;
    for (int i = 0; i < 20 && !(osc & OSC_OSCRDY); i++) {
        ESP_RETURN_ON_ERROR(read32(h, REG_OSC, &osc), TAG, "OSC read");
        if (!(osc & OSC_OSCRDY)) {
            vTaskDelay(1);
        }
    }
    ESP_RETURN_ON_FALSE(osc & OSC_OSCRDY, ESP_ERR_TIMEOUT, TAG,
                        "oscillator not ready (OSC=0x%08" PRIx32 "): check crystal and 3.3 V", osc);

    /* 3. Prove SPI works both ways: write a pattern into message RAM, read it back. */
    const uint32_t pattern = 0x5AA5C33Cu;
    uint32_t back = 0;
    ESP_RETURN_ON_ERROR(write32(h, RAM_START, pattern), TAG, "RAM write");
    ESP_RETURN_ON_ERROR(read32(h, RAM_START, &back), TAG, "RAM read");
    ESP_RETURN_ON_FALSE(back == pattern, ESP_ERR_INVALID_RESPONSE, TAG,
                        "SPI check failed: wrote 0x%08" PRIx32 ", read 0x%08" PRIx32 ": check SCK/SDI/SDO/CS wiring",
                        pattern, back);

    uint32_t con = 0, devid = 0;
    ESP_RETURN_ON_ERROR(read32(h, REG_C1CON, &con), TAG, "C1CON read");
    ESP_RETURN_ON_FALSE(((con >> C1CON_OPMOD_SHIFT) & 0x7) == MCP2518FD_MODE_CONFIG, ESP_ERR_INVALID_STATE, TAG,
                        "not in Configuration mode after reset (C1CON=0x%08" PRIx32 ")", con);
    ESP_RETURN_ON_ERROR(read32(h, REG_DEVID, &devid), TAG, "DEVID read");
    ESP_LOGI(TAG, "chip up: DEVID id %" PRIu32 " rev %" PRIu32, (devid >> 4) & 0xF, devid & 0xF);

    /* 4. Controller, bit timing, FIFOs, filter. All of these need Configuration mode. */
    const struct { uint16_t addr; uint32_t val; } regs[] = {
        /* TXQ and TEF off so FIFO1/FIFO2 own the RAM. ISO CRC on, BRS allowed, stay in config mode. */
        { REG_C1CON,    C1CON_RESET_VALUE & ~(C1CON_TXQEN | C1CON_STEF) },
        { REG_C1NBTCFG, NBTCFG(bt->nbrp, bt->ntseg1, bt->ntseg2, bt->nsjw) },
        { REG_C1DBTCFG, DBTCFG(bt->dbrp, bt->dtseg1, bt->dtseg2, bt->dsjw) },
        { REG_C1TDC,    TDC_AUTO | TDC_TDCO(bt->tdco) },
        { REG_C1FIFOCON(TX_FIFO), FIFOCON_PLSIZE_64 | FIFOCON_FSIZE(TX_DEPTH) | FIFOCON_TXEN },
        { REG_C1FIFOCON(RX_FIFO), FIFOCON_PLSIZE_64 | FIFOCON_FSIZE(RX_DEPTH) | FIFOCON_TFNRFNIE },
        /* Filter 0 with mask 0: accept every ID, standard and extended. */
        { REG_C1FLTOBJ(0), 0 },
        { REG_C1MASK(0),   0 },
    };
    for (size_t i = 0; i < sizeof regs / sizeof regs[0]; i++) {
        ESP_RETURN_ON_ERROR(write32(h, regs[i].addr, regs[i].val), TAG, "write 0x%03x", regs[i].addr);
    }
    ESP_RETURN_ON_ERROR(write8(h, REG_C1FLTCON(0), FLTCON_FLTEN | RX_FIFO), TAG, "filter 0");

    /* 5. INT pin goes low only while the RX FIFO holds a frame. */
    ESP_RETURN_ON_ERROR(write8(h, C1INT_B2_ADDR, C1INT_B2_RXIE), TAG, "C1INT");
    return ESP_OK;
}

/* ---- RX path: INT pin -> task -> queue ---- */

static void IRAM_ATTR int_isr(void *arg)
{
    struct mcp2518fd *h = arg;
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(h->rx_task, &woken);
    portYIELD_FROM_ISR(woken);
}

/* ESP_ERR_NOT_FOUND = RX FIFO empty. */
static esp_err_t read_one_locked(struct mcp2518fd *h, can_frame_t *f)
{
    uint8_t sta = 0;
    ESP_RETURN_ON_ERROR(read8(h, REG_C1FIFOSTA(RX_FIFO), &sta), TAG, "RX FIFOSTA");
    if (!(sta & FIFOSTA_TFNRFNIF)) {
        return ESP_ERR_NOT_FOUND;
    }
    uint32_t ua = 0;
    uint8_t obj[OBJ_MAX];
    ESP_RETURN_ON_ERROR(read32(h, REG_C1FIFOUA(RX_FIFO), &ua), TAG, "RX FIFOUA");
    ESP_RETURN_ON_ERROR(xfer(h, MCP_CMD_READ, (uint16_t)(RAM_START + ua), NULL, obj, sizeof obj), TAG, "RX object");
    ESP_RETURN_ON_ERROR(write8(h, REG_C1FIFOCON(RX_FIFO) + 1, FIFOCON_B1_UINC), TAG, "RX UINC");

    uint32_t r0 = get_le32(obj), r1 = get_le32(obj + 4);
    uint32_t sid = r0 & 0x7FF, eid = (r0 >> 11) & 0x3FFFF;
    f->ext = r1 & OBJ_IDE;
    f->fd = r1 & OBJ_FDF;
    f->brs = r1 & OBJ_BRS;
    f->id = f->ext ? ((sid << 18) | eid) : sid;
    f->len = DLC_TO_LEN[r1 & OBJ_DLC_MASK];
    if (!f->fd && f->len > 8) {
        f->len = 8;                             /* classic CAN: DLC 9..15 still means 8 bytes */
    }
    memcpy(f->data, obj + OBJ_HDR, f->len);
    return ESP_OK;
}

static void rx_task(void *arg)
{
    struct mcp2518fd *h = arg;
    can_frame_t f;
    for (;;) {
        /* The INT pin wakes us. The timeout is only a safety net for a missed edge. */
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
        while (gpio_get_level(h->pin_int) == 0) {
            xSemaphoreTake(h->lock, portMAX_DELAY);
            esp_err_t err = read_one_locked(h, &f);
            xSemaphoreGive(h->lock);
            if (err != ESP_OK) {
                break;
            }
            if (xQueueSend(h->rxq, &f, 0) != pdTRUE) {
                ESP_LOGW(TAG, "RX queue full, frame 0x%" PRIx32 " dropped", f.id);
            }
        }
    }
}

/* ---- Public API ---- */

static void destroy(struct mcp2518fd *h)
{
    if (h->rx_task) {
        gpio_isr_handler_remove(h->pin_int);
        vTaskDelete(h->rx_task);
    }
    if (h->spi) {
        spi_bus_remove_device(h->spi);
    }
    if (h->bus_owned) {
        spi_bus_free(h->host);
    }
    if (h->rxq) {
        vQueueDelete(h->rxq);
    }
    if (h->lock) {
        vSemaphoreDelete(h->lock);
    }
    heap_caps_free(h->tx);
    heap_caps_free(h->rx);
    free(h);
}

esp_err_t mcp2518fd_init(const mcp2518fd_config_t *cfg, mcp2518fd_handle_t *out)
{
    ESP_RETURN_ON_FALSE(cfg && out && cfg->rx_queue_len > 0, ESP_ERR_INVALID_ARG, TAG, "bad arguments");
    const bit_timing_t *bt = cfg->osc_hz == 40000000 ? &TIMING_40MHZ
                           : cfg->osc_hz == 20000000 ? &TIMING_20MHZ : NULL;
    ESP_RETURN_ON_FALSE(bt, ESP_ERR_NOT_SUPPORTED, TAG, "crystal %" PRIu32 " Hz not supported (40 or 20 MHz)", cfg->osc_hz);
    const int spi_max = (int)(cfg->osc_hz / 2 / 100 * 85);
    ESP_RETURN_ON_FALSE(cfg->spi_clock_hz > 0 && cfg->spi_clock_hz <= spi_max, ESP_ERR_INVALID_ARG, TAG,
                        "SPI clock %d Hz out of range, max %d Hz for this crystal", cfg->spi_clock_hz, spi_max);

    esp_err_t ret = ESP_OK;
    struct mcp2518fd *h = calloc(1, sizeof *h);
    ESP_RETURN_ON_FALSE(h, ESP_ERR_NO_MEM, TAG, "no memory");
    h->host = cfg->host;
    h->pin_int = cfg->pin_int;
    h->tx = heap_caps_malloc(XFER_MAX, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    h->rx = heap_caps_malloc(XFER_MAX, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    h->lock = xSemaphoreCreateMutex();
    h->rxq = xQueueCreate(cfg->rx_queue_len, sizeof(can_frame_t));
    ESP_GOTO_ON_FALSE(h->tx && h->rx && h->lock && h->rxq, ESP_ERR_NO_MEM, fail, TAG, "no memory");

    const spi_bus_config_t bus = {
        .sclk_io_num = cfg->pin_sclk,
        .mosi_io_num = cfg->pin_mosi,
        .miso_io_num = cfg->pin_miso,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = XFER_MAX,
    };
    ESP_GOTO_ON_ERROR(spi_bus_initialize(cfg->host, &bus, SPI_DMA_CH_AUTO), fail, TAG, "SPI bus init");
    h->bus_owned = true;
    const spi_device_interface_config_t dev = {
        .mode = 0,
        .clock_speed_hz = cfg->spi_clock_hz,
        .spics_io_num = cfg->pin_cs,
        .queue_size = 2,
    };
    ESP_GOTO_ON_ERROR(spi_bus_add_device(cfg->host, &dev, &h->spi), fail, TAG, "SPI add device");

    ESP_GOTO_ON_ERROR(chip_setup(h, bt), fail, TAG, "chip setup");
    ESP_GOTO_ON_ERROR(set_mode_locked(h, cfg->mode), fail, TAG, "enter mode %d", (int)cfg->mode);

    const gpio_config_t int_pin = {
        .pin_bit_mask = 1ULL << cfg->pin_int,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    ESP_GOTO_ON_ERROR(gpio_config(&int_pin), fail, TAG, "INT pin");
    ret = gpio_install_isr_service(0);
    ESP_GOTO_ON_FALSE(ret == ESP_OK || ret == ESP_ERR_INVALID_STATE, ret, fail, TAG, "GPIO ISR service");
    ret = ESP_OK;                               /* INVALID_STATE = another driver installed it already */

    ESP_GOTO_ON_FALSE(xTaskCreatePinnedToCore(rx_task, "can_rx", 4096, h, cfg->rx_task_prio, &h->rx_task, 1) == pdPASS,
                      ESP_ERR_NO_MEM, fail, TAG, "RX task");
    ESP_GOTO_ON_ERROR(gpio_isr_handler_add(cfg->pin_int, int_isr, h), fail, TAG, "INT handler");
    xTaskNotifyGive(h->rx_task);                /* drain anything that arrived before the handler */

    *out = h;
    return ESP_OK;

fail:
    destroy(h);
    return ret;
}

esp_err_t mcp2518fd_set_mode(mcp2518fd_handle_t h, mcp2518fd_mode_t mode)
{
    ESP_RETURN_ON_FALSE(h, ESP_ERR_INVALID_ARG, TAG, "no handle");
    xSemaphoreTake(h->lock, portMAX_DELAY);
    esp_err_t err = set_mode_locked(h, mode);
    xSemaphoreGive(h->lock);
    return err;
}

esp_err_t mcp2518fd_send(mcp2518fd_handle_t h, const can_frame_t *f)
{
    ESP_RETURN_ON_FALSE(h && f, ESP_ERR_INVALID_ARG, TAG, "bad arguments");
    const int dlc = len_to_dlc(f->len);
    ESP_RETURN_ON_FALSE(dlc >= 0 && (f->fd || (f->len <= 8 && !f->brs)), ESP_ERR_INVALID_ARG, TAG,
                        "bad frame: len %u, fd %d, brs %d", f->len, f->fd, f->brs);
    ESP_RETURN_ON_FALSE(f->id <= (f->ext ? 0x1FFFFFFFu : 0x7FFu), ESP_ERR_INVALID_ARG, TAG,
                        "ID 0x%" PRIx32 " too big", f->id);

    /* Build the TX object: T0 = ID, T1 = flags + DLC, then the payload padded to whole words. */
    uint8_t obj[OBJ_MAX];
    const uint32_t sid = f->ext ? (f->id >> 18) & 0x7FF : f->id;
    const uint32_t eid = f->ext ? f->id & 0x3FFFF : 0;
    const size_t n = OBJ_HDR + ((f->len + 3u) & ~3u);
    put_le32(obj, sid | (eid << 11));
    put_le32(obj + 4, (uint32_t)dlc | (f->ext ? OBJ_IDE : 0) | (f->brs ? OBJ_BRS : 0) | (f->fd ? OBJ_FDF : 0));
    memcpy(obj + OBJ_HDR, f->data, f->len);
    memset(obj + OBJ_HDR + f->len, 0, n - OBJ_HDR - f->len);

    esp_err_t ret = ESP_OK;                     /* name required by ESP_GOTO_ON_* */
    uint8_t sta = 0;
    uint32_t ua = 0;
    xSemaphoreTake(h->lock, portMAX_DELAY);
    ESP_GOTO_ON_ERROR(read8(h, REG_C1FIFOSTA(TX_FIFO), &sta), done, TAG, "TX FIFOSTA");
    if (!(sta & FIFOSTA_TFNRFNIF)) {
        ret = ESP_ERR_NO_MEM;                   /* FIFO full: normal back-pressure, no log */
        goto done;
    }
    ESP_GOTO_ON_ERROR(read32(h, REG_C1FIFOUA(TX_FIFO), &ua), done, TAG, "TX FIFOUA");
    ESP_GOTO_ON_ERROR(xfer(h, MCP_CMD_WRITE, (uint16_t)(RAM_START + ua), obj, NULL, n), done, TAG, "TX object");
    ESP_GOTO_ON_ERROR(write8(h, REG_C1FIFOCON(TX_FIFO) + 1, FIFOCON_B1_UINC | FIFOCON_B1_TXREQ), done, TAG, "TX request");
done:
    xSemaphoreGive(h->lock);
    return ret;
}

esp_err_t mcp2518fd_receive(mcp2518fd_handle_t h, can_frame_t *f, TickType_t timeout)
{
    ESP_RETURN_ON_FALSE(h && f, ESP_ERR_INVALID_ARG, TAG, "bad arguments");
    return xQueueReceive(h->rxq, f, timeout) == pdTRUE ? ESP_OK : ESP_ERR_TIMEOUT;
}
