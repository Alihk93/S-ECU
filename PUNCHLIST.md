# PUNCHLIST — S-ECU

Work order (CLAUDE.md §0 rule 9): **datasheets + part list → M1 → M2 → M3** (schematic starts when ECU_TESTER or SmartPLC ships), then M4 → M10.

## Milestones

- [x] **M0** — scaffold + IDF 6.1 project. Local build ✅, CI green ✅ (2026-11-28).
- [ ] **M4** — dev-kit bring-up: CAN FD loopback frame + W5500 gets an IP
  - [x] Dev-kit pin map (`components/board/include/board_pins.h`)
  - [x] MCP2518FD driver + boot self-test in internal loopback: builds, 0 warnings
  - [ ] Run it on the DevKit: log must say `M4 CAN FD loopback: PASS (3/3 frames)`
  - [ ] W5500 gets an IP (needs `espressif/w5500` from the component registry)
- [ ] **M5** — USB host link + Python ping, CRC OK
- [ ] **M6** — ISO-TP + UDS over CAN: VIN (0x22 F190), DTCs (0x19)
- [ ] **M7** — DoIP: discovery (UDP), routing activation, UDS over DoIP
- [ ] **M8** — K-Line: 5-baud + fast init, KWP2000 DTCs
- [ ] **M9** — flashing pipeline + `flash_guard` (bench ECU only)
- [ ] **M1** — schematic: power, MCU, USB *(after ECU_TESTER or SmartPLC ships)*
- [ ] **M2** — schematic: CAN FD, Ethernet, K-Line, DoIP activation, `J_CAN2` header; `docs/PINMAP.md` frozen
- [ ] **M3** — PCB layout, DRC, 3D check with OBD connector
- [ ] **M10** — secure boot, flash encryption, OTA/USB update

## Open items

- [ ] Ali: approve `hardware/PARTS.md` (N16R2 module, two-chip CAN FD).
- [ ] Ali: save the missing datasheets (`hardware/PARTS.md` §5).
- [ ] **BLOCKER for the Ethernet sheet:** DoIP pair direction on OBD 3/11 and 12/13 (`hardware/PARTS.md` §4).
- [ ] Choose the OBD-II male plug (LCSC first, else Taobao link).

- [ ] Ali: confirm the defaults still open — Q1 (owner: MooN product or TON?), Q2, Q3, Q4, Q5, Q7 (MCP251863 2-in-1?), Q9.
- [ ] On hold (breakout testing skipped 2026-12-22): get the bench hardware in `docs/BENCH_BOM.md` (section A first). Check the MCP2518FD board's crystal: 40 MHz assumed (`BOARD_CANFD_OSC_HZ`).
- [ ] M4: add `espressif/w5500` from the component registry. It is not inside IDF 6.1's `esp_eth`.
- [ ] Later: CAN bit rates are fixed at 500 k / 2 M. Make them settable before M6 (some cars use 250 k, some FD buses 5 M).
- [ ] Later: MCP2518FD RAM ECC is off. Turn it on (and clear the RAM at init) before M9 flashing.
- [ ] M5: there is only one native USB port, so pick how logs and the host link share it. Option A: USB-Serial-JTAG with both on one framed stream. Option B: TinyUSB with 2 CDC ports, one for logs and one for the host link.
- [ ] Before M2: check OBD pins 3/11/12/13 + pin 8 against ISO 13400-3 (option 1 assumed).
- [ ] Push tag `s-ecu-dashboard-sim-final` to GitHub so the old dashboard code is kept there too.
