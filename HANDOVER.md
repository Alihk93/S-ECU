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
