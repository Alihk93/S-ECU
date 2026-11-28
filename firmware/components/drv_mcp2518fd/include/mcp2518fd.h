#pragma once
/*
 * MCP2518FD CAN FD controller driver (also fits MCP251863 = MCP2518FD + transceiver).
 *
 * - SPI, interrupt driven: the INT pin wakes a "can_rx" task (core 1) that
 *   drains the chip's RX FIFO into a FreeRTOS queue. mcp2518fd_receive() reads that queue.
 * - Bit rates are fixed for now: 500 kbit/s arbitration, 2 Mbit/s data, 80 % sample point.
 * - Thread safe: one mutex guards the SPI device.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "driver/spi_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/** One classic CAN or CAN FD frame. */
typedef struct {
    uint32_t id;        /**< 11-bit, or 29-bit when ext is set */
    uint8_t  len;       /**< payload bytes: 0..8, FD also 12/16/20/24/32/48/64 */
    bool     ext;       /**< 29-bit identifier */
    bool     fd;        /**< CAN FD frame */
    bool     brs;       /**< FD only: switch to the data bit rate for the payload */
    uint8_t  data[64];
} can_frame_t;

typedef enum {
    MCP2518FD_MODE_NORMAL_FD    = 0,    /**< live bus: CAN FD and classic frames */
    MCP2518FD_MODE_LOOPBACK_INT = 2,    /**< TX goes straight to RX inside the chip; pins stay idle */
    MCP2518FD_MODE_LISTEN_ONLY  = 3,    /**< receive only, never ACKs: safe for sniffing */
    MCP2518FD_MODE_CONFIG       = 4,
} mcp2518fd_mode_t;

typedef struct {
    spi_host_device_t host;
    int pin_sclk, pin_mosi, pin_miso, pin_cs, pin_int;
    int spi_clock_hz;           /**< max 0.85 x osc_hz / 2 (datasheet) */
    uint32_t osc_hz;            /**< crystal on the board: 40 or 20 MHz */
    mcp2518fd_mode_t mode;      /**< mode entered at the end of init */
    size_t rx_queue_len;        /**< frames buffered for mcp2518fd_receive() */
    UBaseType_t rx_task_prio;
} mcp2518fd_config_t;

typedef struct mcp2518fd *mcp2518fd_handle_t;

/** Bring up the SPI bus, reset and configure the chip, start the RX task. */
esp_err_t mcp2518fd_init(const mcp2518fd_config_t *cfg, mcp2518fd_handle_t *out);

esp_err_t mcp2518fd_set_mode(mcp2518fd_handle_t h, mcp2518fd_mode_t mode);

/** Queue one frame for sending. ESP_ERR_NO_MEM = the chip's TX FIFO is full, try again. */
esp_err_t mcp2518fd_send(mcp2518fd_handle_t h, const can_frame_t *f);

/** Wait up to `timeout` ticks for a received frame. ESP_ERR_TIMEOUT if none came. */
esp_err_t mcp2518fd_receive(mcp2518fd_handle_t h, can_frame_t *f, TickType_t timeout);

#ifdef __cplusplus
}
#endif
