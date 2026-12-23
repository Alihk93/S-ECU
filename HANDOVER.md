# HANDOVER — S-ECU

## 2026-11-28 — M0 scaffold

**Done**
- Repo restarted from scratch (Ali's call). The old dashboard simulator lives on under the local tag `s-ecu-dashboard-sim-final` (commit `bb9b503`). It is not pushed yet.
- `CLAUDE.md` = the OBD-II plan with Ali's answers in it: Q6 2nd CAN → test header `J_CAN2`, Q8 name → S-ECU, firmware first / PCB after SIS, ESP-IDF 6.1.
- `firmware/`: IDF 6.1 project. `app_main` prints a boot banner (fw version, chip rev, flash size, PSRAM size). Config: esp32s3, 16 MB flash, octal PSRAM, two 4 MB OTA slots, partition table at 0x10000 (room for the M10 secure-boot bootloader). `idf.py build` passes with 0 warnings; app = 154 KB.
- `.github/workflows/firmware.yml`: builds `firmware/` in the `espressif/idf:v6.1` image.
- `.vscode/settings.json`: points at IDF 6.1 and `firmware/`. Port and JTAG settings are unchanged.
- Firm memo files restored: `model-picker.md`, `CLAUDE-md-sync-block.md`, `schematic-rules.md`.
- TON dashboard: the S-ECU entry got chip + notes. Status is still `hold`.

**Next**
- First push → CI green → M0 done.
- M4 dev-kit bring-up (MCP2518FD on SPI3, W5500 on SPI2). The first step is picking the breakout pin map.

**Open issues** → `PUNCHLIST.md` (open defaults Q1/Q2/Q3/Q4/Q5/Q7/Q9, the USB console vs host-link choice for M5, W5500 now comes from the component registry).

## 2026-11-28 (later) — M4 part 1: CAN FD driver

**Done**
- M0 closed: the 18:30 sweep pushed both commits, and CI (`firmware` workflow) is green.
- `firmware/components/board/include/board_pins.h`: dev-kit pin map + wiring table. MCP2518FD on SPI3 (GPIO4/5/6/7, INT 15). W5500 pins reserved on SPI2 (GPIO10–14, RST 21).
- `firmware/components/drv_mcp2518fd/`: CAN FD driver. Reset → oscillator check → SPI read-back test → 500 k / 2 M bit timing → FIFO1 TX (8 deep), FIFO2 RX (16 deep), accept-all filter. INT pin → `can_rx` task (core 1) → queue.
- `main.c`: at boot, sends 3 frames in internal loopback (64-byte FD + BRS, classic 11-bit, 29-bit OBD) and logs PASS/FAIL.
- `CONFIG_FREERTOS_HZ=1000`. Build passes, 0 warnings, app 207 KB.

**Not verified:** nothing has run on hardware yet. The register map is written from the datasheet, so the first DevKit run is the real test.

**Next**
- Wire the MCP2518FD breakout per `board_pins.h`, flash, and look for `M4 CAN FD loopback: PASS (3/3 frames)`.
- M4 part 2: W5500 via `espressif/w5500` (registry download) → DHCP IP.

## 2026-12-22 — PCB track: datasheets + part list

**Done**
- Ali: skip breakout testing, PCB first. Datasheets and parts only until ECU_TESTER or SmartPLC ships. DoIP stays. Gemini allowed.
- `hardware/PARTS.md`: draft part list, reasons, references. `hardware/datasheets/`: 10 PDFs.

**Next**
- Ali: approve the part changes, save the missing datasheets, settle the DoIP pair direction.
- When a designer is free: M1 schematic (power, MCU, USB).

**Not verified:** the CAN FD driver has never run on hardware.
