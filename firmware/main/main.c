/*
 * S-ECU — OBD-II multi-protocol diagnostic interface (ESP32-S3-WROOM-1 N16R8)
 *
 * M0: boot banner. Proves toolchain, target, flash + PSRAM config.
 *     Expect "flash 16 MB, PSRAM 8 MB" on a real N16R8.
 * M4: CAN FD self-test in the MCP2518FD's internal loopback. Needs only the
 *     breakout on SPI3 (wiring in board_pins.h), no transceiver and no bus.
 */
#include <inttypes.h>
#include <string.h>
#include "esp_err.h"
#include "esp_log.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_psram.h"
#include "esp_app_desc.h"
#include "board_pins.h"
#include "mcp2518fd.h"

static const char *TAG = "s-ecu";

/* Send each test frame through the chip's internal loopback and check it comes back unchanged. */
static void canfd_loopback_test(void)
{
    const mcp2518fd_config_t cfg = {
        .host = BOARD_CANFD_SPI_HOST,
        .pin_sclk = BOARD_CANFD_PIN_SCLK,
        .pin_mosi = BOARD_CANFD_PIN_MOSI,
        .pin_miso = BOARD_CANFD_PIN_MISO,
        .pin_cs = BOARD_CANFD_PIN_CS,
        .pin_int = BOARD_CANFD_PIN_INT,
        .spi_clock_hz = BOARD_CANFD_SPI_HZ,
        .osc_hz = BOARD_CANFD_OSC_HZ,
        .mode = MCP2518FD_MODE_LOOPBACK_INT,
        .rx_queue_len = 32,
        .rx_task_prio = 20,
    };
    mcp2518fd_handle_t can;
    esp_err_t err = mcp2518fd_init(&cfg, &can);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "M4 CAN FD loopback: FAIL, init (%s)", esp_err_to_name(err));
        return;
    }

    static can_frame_t tests[] = {
        { .id = 0x7E0,      .len = 64, .fd = true, .brs = true },  /* FD, 64 bytes, fast data phase */
        { .id = 0x7DF,      .len = 8,  .data = { 0x02, 0x01, 0x00 } },  /* classic OBD request */
        { .id = 0x18DB33F1, .len = 8,  .ext = true, .data = { 0x02, 0x01, 0x00 } },  /* 29-bit OBD request */
    };
    for (int i = 0; i < 64; i++) {
        tests[0].data[i] = (uint8_t)i;
    }

    int passed = 0;
    const int count = sizeof tests / sizeof tests[0];
    for (int i = 0; i < count; i++) {
        const can_frame_t *tx = &tests[i];
        can_frame_t rx;
        err = mcp2518fd_send(can, tx);
        if (err == ESP_OK) {
            err = mcp2518fd_receive(can, &rx, pdMS_TO_TICKS(100));
        }
        const bool ok = err == ESP_OK && rx.id == tx->id && rx.ext == tx->ext && rx.fd == tx->fd &&
                        rx.brs == tx->brs && rx.len == tx->len && memcmp(rx.data, tx->data, tx->len) == 0;
        if (ok) {
            passed++;
        } else {
            ESP_LOGE(TAG, "frame 0x%" PRIx32 " (%u bytes): %s", tx->id, tx->len,
                     err != ESP_OK ? esp_err_to_name(err) : "came back different");
        }
    }
    if (passed == count) {
        ESP_LOGI(TAG, "M4 CAN FD loopback: PASS (%d/%d frames)", passed, count);
    } else {
        ESP_LOGE(TAG, "M4 CAN FD loopback: FAIL (%d/%d frames)", passed, count);
    }
}

void app_main(void)
{
    const esp_app_desc_t *app = esp_app_get_description();
    esp_chip_info_t chip;
    uint32_t flash_bytes = 0;

    esp_chip_info(&chip);
    ESP_ERROR_CHECK(esp_flash_get_size(NULL, &flash_bytes));

    ESP_LOGI(TAG, "S-ECU OBD-II interface, fw %s, IDF %s", app->version, app->idf_ver);
    ESP_LOGI(TAG, "ESP32-S3 rev v%d.%d, %d cores, flash %" PRIu32 " MB, PSRAM %u MB",
             chip.revision / 100, chip.revision % 100, chip.cores,
             flash_bytes / (1024 * 1024),
             (unsigned)(esp_psram_get_size() / (1024 * 1024)));

    canfd_loopback_test();
}
