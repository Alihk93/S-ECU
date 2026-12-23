#pragma once
/*
 * S-ECU dev-kit pin map: M4 bring-up on ESP32-S3-DevKitC-1 N16R8 + breakouts.
 * The real PCB pin map gets frozen later in docs/PINMAP.md (M2).
 *
 * Keep free:  GPIO0/3/45/46 strapping     GPIO19/20 native USB
 *             GPIO26-37 flash + octal PSRAM
 *             GPIO39-42 JTAG (ESP-Prog)   GPIO43/44 UART0 console
 *
 * Wiring (breakout pin -> DevKit GPIO). Power: 3.3 V + GND.
 * The MikroE MCP2518FD Click ALSO needs 5 V (DevKit 5V pin) for its CAN
 * transceiver. Set its logic jumper to 3.3 V: the ESP32-S3 is not 5 V tolerant.
 *
 *   MCP2518FD board        W5500 module
 *   SCK  -> GPIO4          SCLK -> GPIO12
 *   SDI  -> GPIO5          MOSI -> GPIO11
 *   SDO  -> GPIO6          MISO -> GPIO13
 *   CS   -> GPIO7          CS   -> GPIO10
 *   INT  -> GPIO15         INT  -> GPIO14
 *                          RST  -> GPIO21
 */

/* MCP2518FD CAN FD controller: SPI3, through the GPIO matrix. */
#define BOARD_CANFD_SPI_HOST    SPI3_HOST
#define BOARD_CANFD_PIN_SCLK    4
#define BOARD_CANFD_PIN_MOSI    5   /* ESP -> MCP SDI */
#define BOARD_CANFD_PIN_MISO    6   /* MCP SDO -> ESP */
#define BOARD_CANFD_PIN_CS      7
#define BOARD_CANFD_PIN_INT     15  /* MCP INT, active low */
#define BOARD_CANFD_SPI_HZ      10000000  /* jumper wires: stay at 10 MHz */
/* Crystal on the MCP2518FD breakout. Most have 40 MHz. Set 20000000 for a 20 MHz one. */
#define BOARD_CANFD_OSC_HZ      40000000

/* W5500 Ethernet: SPI2 (FSPI) on its IO_MUX pins. Used from M4 part 2. */
#define BOARD_ETH_SPI_HOST      SPI2_HOST
#define BOARD_ETH_PIN_CS        10
#define BOARD_ETH_PIN_MOSI      11
#define BOARD_ETH_PIN_SCLK      12
#define BOARD_ETH_PIN_MISO      13
#define BOARD_ETH_PIN_INT       14
#define BOARD_ETH_PIN_RST       21
