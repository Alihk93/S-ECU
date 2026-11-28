#pragma once
/*
 * MCP2518FD register map: only what this driver uses.
 * Source: Microchip MCP2518FD datasheet (DS20006027), register map tables.
 * All registers are little-endian: the address points at byte 0 (bits 7:0).
 */

/* SPI instruction (upper 4 bits of the 2-byte command header). */
#define MCP_CMD_RESET           0x0
#define MCP_CMD_WRITE           0x2
#define MCP_CMD_READ            0x3

/* CAN FD controller SFRs. FIFO m (1..31) sits 12 bytes after FIFO m-1; m = 0 is the TXQ. */
#define REG_C1CON               0x000
#define REG_C1NBTCFG            0x004
#define REG_C1DBTCFG            0x008
#define REG_C1TDC               0x00C
#define REG_C1INT               0x01C
#define REG_C1FIFOCON(m)        (0x050 + 12 * (m))
#define REG_C1FIFOSTA(m)        (0x054 + 12 * (m))
#define REG_C1FIFOUA(m)         (0x058 + 12 * (m))
#define REG_C1FLTCON(n)         (0x1D0 + (n))       /* one byte per filter */
#define REG_C1FLTOBJ(n)         (0x1F0 + 8 * (n))
#define REG_C1MASK(n)           (0x1F4 + 8 * (n))

/* Message RAM (2 KB). Read and write it in whole 32-bit words only. */
#define RAM_START               0x400

/* Device SFRs. */
#define REG_OSC                 0xE00
#define REG_DEVID               0xE14

/* C1CON */
#define C1CON_RESET_VALUE       0x04980760u
#define C1CON_STEF              (1u << 19)          /* store transmitted frames in the TEF */
#define C1CON_TXQEN             (1u << 20)          /* reserve RAM for the TX queue */
#define C1CON_OPMOD_SHIFT       21                  /* bits 23:21 = current mode */
#define C1CON_B3_ADDR           (REG_C1CON + 3)     /* byte 3: REQOP in bits 2:0 */
#define C1CON_B2_ADDR           (REG_C1CON + 2)     /* byte 2: OPMOD in bits 7:5 */

/* C1NBTCFG / C1DBTCFG / C1TDC. Every field holds (value - 1), TDCO excepted. */
#define NBTCFG(brp, tseg1, tseg2, sjw) \
    (((uint32_t)(brp) << 24) | ((uint32_t)(tseg1) << 16) | ((uint32_t)(tseg2) << 8) | (uint32_t)(sjw))
#define DBTCFG(brp, tseg1, tseg2, sjw) \
    (((uint32_t)(brp) << 24) | ((uint32_t)(tseg1) << 16) | ((uint32_t)(tseg2) << 8) | (uint32_t)(sjw))
#define TDC_AUTO                (2u << 16)          /* TDCMOD = auto */
#define TDC_TDCO(x)             ((uint32_t)(x) << 8)

/* C1INT byte 2 = interrupt enables 23:16. */
#define C1INT_B2_ADDR           (REG_C1INT + 2)
#define C1INT_B2_RXIE           (1u << 1)

/* C1FIFOCONm */
#define FIFOCON_TFNRFNIE        (1u << 0)           /* RX: interrupt when not empty */
#define FIFOCON_TXEN            (1u << 7)           /* FIFO is a TX FIFO */
#define FIFOCON_FSIZE(depth)    ((uint32_t)((depth) - 1) << 24)
#define FIFOCON_PLSIZE_64       (7u << 29)          /* 64-byte payload per object */
#define FIFOCON_B1_UINC         (1u << 0)           /* byte 1: bump the FIFO pointer */
#define FIFOCON_B1_TXREQ        (1u << 1)           /* byte 1: request transmission */

/* C1FIFOSTAm byte 0 */
#define FIFOSTA_TFNRFNIF        (1u << 0)           /* TX: not full / RX: not empty */

/* C1FLTCONn byte */
#define FLTCON_FLTEN            (1u << 7)

/* OSC */
#define OSC_OSCRDY              (1u << 10)

/* Message object word 1 (T1 / R1) */
#define OBJ_DLC_MASK            0x0Fu
#define OBJ_IDE                 (1u << 4)
#define OBJ_BRS                 (1u << 6)
#define OBJ_FDF                 (1u << 7)
