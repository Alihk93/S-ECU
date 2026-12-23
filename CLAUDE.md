# CLAUDE.md — S-ECU: OBD-II Multi-Protocol Diagnostic & ECU Flashing Interface

> **Name:** `S-ECU` (Smart ECU) — confirmed by Ali 2026-11-28.
> **Owner:** Ali — MooN Technology
> **Status:** M0 done (CI green). PCB track: collecting datasheets and parts. No schematic yet (see §0 rule 9).
> **History:** this repo used to hold the S-ECU *dashboard simulator*. Ali restarted it from scratch on 2026-11-28. The old code is kept under git tag `s-ecu-dashboard-sim-final`.
> **Origin:** Inspired by a public OBD-II interface post (ESP32-S3 + MCP2518FD + W5500). **This is a clean-room design.** Do NOT copy that board's schematic, layout, or firmware. Use public datasheets and standards only.

---

## 0. Read me first (rules for Claude Code)

1. **Interview Ali before building anything.** Section 9 lists open questions. Ask them first, in simple words, one small group at a time.
2. **Explain like Ali is 5.** Short sentences. Simple analogies. No wall of jargon.
3. **Show changes as VSCode-style diffs** (`+` / `−`) and explain step by step.
4. **Flag every assumption** with `⚠️ ASSUMPTION:` so Ali can confirm or reject it.
5. **Give opinionated recommendations with tradeoffs**, not open-ended "what do you want?" questions.
6. **Small, surgical changes.** One milestone at a time. Each milestone has a clear "done" test.
7. When a session ends, update `HANDOVER.md` (what was done, what's next, open issues) and tick `PUNCHLIST.md`.
8. Finish every task with **max 3 short bullets** saying what was made and what's important about how it works.
9. **PCB track first** (Ali, 2026-12-22; replaces "firmware first"). Breakout testing (M4 on dev kits) is skipped for now. Work now = datasheets, references and the part list only. **No schematic until ECU_TESTER or SmartPLC ships**: both PCB designers have a board in flight. Order after that: M1 → M2 → M3, then firmware on our own board.
10. **Main-checkout work:** `touch .git/ton-busy` at task start, remove it after the commit. Otherwise the 18:30 end-of-day sweep may push half-done work as "chore: end-of-day sync".

---

## 1. What this device is (simple version)

A small box that plugs into a car's OBD-II port. It talks to the car's computers (ECUs) in **three car languages**:

| Language | Like… | Used by |
|---|---|---|
| **CAN / CAN FD** | The car's main "group chat" | Almost all cars 2008+ |
| **DoIP (Ethernet)** | A fast "internet cable" into the car | New BMW, VW group, Volvo, etc. |
| **K-Line (KWP2000)** | An old "walkie-talkie" line | Older cars (~1996–2008) |

A PC talks to the box over **USB-C**. *(Optional: Wi-Fi/BLE to a phone — see §9.)*

Two jobs:
- **Diagnostics:** read fault codes, live data, ECU info.
- **Flashing:** write new software into an ECU (advanced — see §7 safety rules).

---

## 2. Hardware architecture

```
                 ┌──────────────── USB-C (native USB, CDC) ──── PC
                 │
            ┌────┴─────┐  SPI2 (FSPI) ──► W5500 ──► Magnetics ──► OBD 3/11/12/13 (Ethernet)
 12V ──►PWR─┤ ESP32-S3 │  SPI3        ──► MCP2518FD ──► CAN-FD XCVR ──► OBD 6/14 (CAN)
 (pin16)    │ N16R8    │  TWAI        ──► CAN XCVR ──► J_CAN2 test header (2nd classic CAN, NOT on OBD)
            │          │  UART        ──► K-Line XCVR ──► Relay ──► OBD 7 (K-Line)
            │          │  GPIO        ──► DoIP activation switch ──► OBD 8
            │          │  ADC         ◄── VBAT divider (battery voltage monitor)
            └──────────┘  GPIO        ──► Status LEDs, BOOT/RESET buttons
```

### 2.1 Key parts (recommended)

| Block | Part | Why |
|---|---|---|
| MCU | **ESP32-S3-WROOM-1 N16R8** | Ali already uses it (ECU_TESTER, S-ECU). Native USB, 2 free SPI buses, TWAI, Wi-Fi/BLE. |
| CAN FD controller | **MCP2518FD** (or MCP251863 = controller + transceiver in one chip) | S3 has no CAN FD. Proven, up to 8 Mbps data phase. |
| CAN FD transceiver | **TCAN1044AV** or **MCP2562FD** | Rated for CAN FD, 3.3 V logic I/O (VIO pin). |
| 2nd classic CAN | Native **TWAI** + 3.3 V CAN transceiver → 3-pin header `J_CAN2` (CANH / CANL / GND) | Ali, 2026-11-28 (Q6): bench use only. OBD pins 3/11 stay Ethernet. |
| Ethernet | **W5500** + 100BASE-TX magnetics | S3 has no Ethernet MAC. ESP-IDF has a W5500 `esp_eth` driver. 10/100 is enough for DoIP. |
| K-Line | **L9637D** or **SI9241** | Standard ISO 9141 transceiver, 12 V tolerant. |
| K-Line isolation | Small signal relay (or analog switch) | Fully disconnects K-Line from pin 7 when not used. |
| DoIP activation | MOSFET/relay switch on pin 8 | Turns on the car's DoIP Ethernet. |
| Power | TVS (SMBJ/SMCJ, ~24–33 V standoff) + reverse-polarity protection (P-FET or ideal-diode controller) + LC filter + **buck 12 V→3.3 V** (automotive-grade, ≥40 V input rating) | Car power is dirty: load dump, cranking dips, reverse hookup. |
| USB | USB-C receptacle, ESD array, 5.1 kΩ CC pull-downs | Native USB on GPIO19/20. |

⚠️ ASSUMPTION: Device runs from the car (pin 16) **or** from USB-C alone for bench work. Need diode-OR / power-path between VBAT-buck and USB 5 V.

⚠️ ASSUMPTION: Buck input rating ≥40 V to survive suppressed load dump (ISO 16750-2). Verify TVS clamp vs. buck max input.

### 2.2 OBD-II (SAE J1962) pin map used

| Pin | Signal | Block |
|---|---|---|
| 4 | Chassis GND | Power |
| 5 | Signal GND | Power |
| 6 | CAN-H | CAN FD |
| 14 | CAN-L | CAN FD |
| 7 | K-Line | K-Line (via relay) |
| 8 | DoIP activation line | DoIP activation |
| 3 / 11 | Ethernet RX+ / RX− | W5500 |
| 12 / 13 | Ethernet TX+ / TX− | W5500 |
| 16 | Battery +12 V | Power |

⚠️ ASSUMPTION: Ethernet pin assignment and activation-line behaviour follow **ISO 13400-3 option 1**. **Verify against the standard before schematic freeze** — some OEMs differ.

### 2.3 ESP32-S3 pin rules (do not break)

- Avoid strapping pins **GPIO0, 3, 45, 46** for peripheral signals.
- **GPIO19/20** = native USB D−/D+ (reserved).
- **GPIO35/36/37** = used by octal PSRAM on N16R8 (reserved).
- W5500 on **SPI2 (FSPI)**, MCP2518FD on **SPI3** — **separate buses**, no shared SPI.
- Both W5500 and MCP2518FD need an **INT** pin each (interrupt-driven, no polling).
- Final pin assignment to be decided in KiCad schematic phase and recorded in `docs/PINMAP.md`.

### 2.4 PCB notes (KiCad)

- 4-layer recommended (signal / GND / PWR / signal).
- Ethernet: 100 Ω differential pairs, short, matched, keep away from the buck inductor.
- CAN: 120 Ω differential, split-termination **optional and jumper-selectable** (OFF by default — the car already has termination).
- Antenna keep-out under/around the module (no copper, no GND pour).
- Buck switching loop small; inductor away from CAN/Ethernet.
- Mounting holes + OBD connector mechanical support (connector takes all the plug-in force).

---

## 3. Firmware architecture (ESP-IDF v6.1, FreeRTOS)

⚠️ ASSUMPTION: ESP-IDF **v6.1** (the firm's certified version, installed at `~/ESP_IDF/Version_6.1/v6.1/esp-idf`), not v5.5.x. Two things changed in 6.x that matter here (both checked in the local IDF tree):
- The **W5500** Ethernet driver is no longer inside `esp_eth`. Add it from the component registry (`espressif/w5500`) at M4.
- **TWAI** has only the new driver API (`esp_twai.h`, `esp_twai_onchip.h`). The old `driver/twai.h` is gone.

Components are added **when their milestone starts**, not as empty stubs. Planned layout:

```
firmware/
├── main/                 app_main, task startup, config        (M0 ✅)
├── components/
│   ├── board/            pin map, power monitor (VBAT ADC), LEDs, relays   (M4: dev-kit pin map ✅)
│   ├── drv_mcp2518fd/    CAN FD driver (SPI3, IRQ-driven, TX/RX FIFOs)     (M4: builds, not yet on HW)
│   ├── drv_twai/         classic CAN on native TWAI → J_CAN2 test header
│   ├── drv_kline/        UART + 5-baud init + fast init (bit-bang TX)
│   ├── net_doip/         W5500 via esp_eth + lwIP, DoIP client (ISO 13400-2)
│   ├── isotp/            ISO 15765-2 transport (CAN + CAN FD frames)
│   ├── uds/              UDS client (ISO 14229) services
│   ├── kwp2000/          KWP2000 (ISO 14230) services
│   ├── host_link/        USB CDC protocol to PC (framed, CRC)
│   └── flash_guard/      safety checks for ECU flashing (§7)
└── test/                 Unity tests for isotp, uds, framing
```

### 3.0 Build

```bash
. ~/.espressif/tools/activate_idf_v6.1.sh   # never pipe this — a pipe loses the PATH changes
cd firmware
idf.py build                                 # target esp32s3 comes from sdkconfig.defaults
idf.py -p /dev/ttyACM0 flash monitor         # native USB; a DevKit's UART port is /dev/ttyUSB0
```

- Flash layout (`firmware/partitions.csv`): two 4 MB OTA app slots on the 16 MB flash, so M10 updates never need a re-partition.
- Firmware version lives in `firmware/CMakeLists.txt` (`PROJECT_VER`). It is set by hand because `git describe` would otherwise report the old dashboard tag.
- CI: `.github/workflows/firmware.yml` builds `firmware/` in the `espressif/idf:v6.1` image on every push and PR.

### 3.1 Task layout (suggested)

| Task | Core | Priority | Job |
|---|---|---|---|
| `can_rx` | 1 | High | Service MCP2518FD IRQ, push frames to queue |
| `doip` | 1 | Mid-high | TCP 13400 session, routing activation, alive check |
| `kline` | 1 | Mid-high | Strict inter-byte timing (P1–P4) |
| `isotp/uds` | 0 | Mid | Protocol state machines |
| `host_link` | 0 | Mid | USB CDC commands in / results out |
| `monitor` | 0 | Low | VBAT, temperature, LEDs, watchdog |

- Use **queues** between drivers and protocol layers. **Mutex** around any shared state (dual-core safety).
- Task watchdog enabled on all tasks.
- NVS: store config only (no high-frequency writes — NVS wear).
- Production: **secure boot + flash encryption** before shipping to customers.

### 3.2 Host link (USB CDC) — draft frame

```
[0xA5][LEN_L][LEN_H][CMD][PAYLOAD...][CRC16]
```
⚠️ ASSUMPTION: Own simple protocol first. J2534 / SAE J2534 pass-thru DLL is a **later** option (see §9).

---

## 4. Protocol stack summary

| Layer | CAN / CAN FD | DoIP | K-Line |
|---|---|---|---|
| Physical | MCP2518FD + XCVR | W5500 + magnetics | L9637D |
| Transport | ISO-TP (ISO 15765-2) | DoIP (ISO 13400-2), TCP/UDP 13400 | ISO 14230-2 |
| Application | UDS (ISO 14229) / OBD (SAE J1979) | UDS (ISO 14229) | KWP2000 (ISO 14230-3) |

---

## 5. Milestones (one at a time — each has a "done" test)

Order now (§0 rule 9): **datasheets + part list → M1 → M2 → M3**, then firmware M4 → M9 on our own board, then M10. The CAN FD driver from M4 builds but has never run on hardware. `PUNCHLIST.md` tracks progress.

| # | Milestone | Done when… |
|---|---|---|
| M0 | Repo scaffold, `CLAUDE.md`, `HANDOVER.md`, `PUNCHLIST.md`, IDF project builds | `idf.py build` passes, CI green |
| M1 | Schematic in KiCad (power, MCU, USB first) | ERC clean, Ali reviews |
| M2 | Schematic: CAN FD, Ethernet, K-Line, DoIP activation | ERC clean, pin map frozen in `PINMAP.md` |
| M3 | PCB layout + DRC + 3D check with OBD connector | DRC clean, fab files out |
| M4 | **Bring-up on dev kit first:** S3 DevKit + MCP2518FD breakout + W5500 breakout | Loopback CAN FD frame + W5500 gets IP |
| M5 | USB host link + PC test script (Python) | PC sends ping, device replies with CRC OK |
| M6 | ISO-TP + UDS over CAN: read VIN (0x22 F190), read DTCs (0x19) | Works on a real car or bench ECU |
| M7 | DoIP: vehicle discovery (UDP), routing activation, UDS over DoIP | Reads VIN from a DoIP car |
| M8 | K-Line: 5-baud + fast init, KWP2000 read DTCs | Works on an older car |
| M9 | Flashing pipeline (0x10/0x27/0x34/0x36/0x37) with `flash_guard` | Flashes a **bench ECU** safely, never a customer car first |
| M10 | Production: secure boot, flash encryption, OTA/USB update | Signed image boots, unsigned rejected |

---

## 6. Test setup (recommended)

- Bench 12 V supply with current limit (start at 0.5 A).
- USB-CAN analyzer (e.g. PCAN or a second ESP32 TWAI node) to watch the bus.
- Spare/junkyard ECU for bench tests — **never test flashing on a real car first.**
- Logic analyzer for SPI and K-Line timing.
- Wireshark on a PC for DoIP packets.

---

## 7. Safety rules (flashing) — `flash_guard`

Flashing a car computer wrong can **brick it** (make it dead). So:

1. **Refuse to flash** if VBAT < 12.5 V or > 15 V (car should be on a battery charger).
2. Never interrupt a running transfer; disable all other bus traffic during flash.
3. Verify image size/checksum **before** erase.
4. Keep `TesterPresent` alive; handle `0x78 responsePending` correctly.
5. Seed/key (security access, `0x27`) algorithms are **per-manufacturer**. Only use algorithms Ali has the right to use. Keep them in a separate, pluggable module — not hard-coded in the core.
6. Log every flash session (start, blocks, result) to the PC.

---

## 8. Out of scope (for now)

- J1850 PWM/VPW (pins 2/10) — old US Ford/GM.
- Copying any part of the reference design.
- Cloud features / RainMaker.

---

## 9. Open questions — ASK ALI FIRST

**Answered (2026-11-28):** Q6 → 2nd classic CAN goes to a **test header only** (`J_CAN2`), not to OBD pins. Q8 → name is **S-ECU**. Also decided: S-ECU repo restarts from scratch (old code under tag `s-ecu-dashboard-sim-final`), and firmware goes first while the PCB waits for SIS to ship.

**Answered (2026-12-22):** DoIP stays in v1 (W5500 + magnetics + pin 8 switch). Breakout testing skipped, PCB track first.

**Still on defaults (not yet confirmed by Ali):** Q1, Q2, Q3, Q4, Q5, Q7, Q9.

| # | Question | My default if no answer |
|---|---|---|
| Q1 | Who is it for? MooN product, a client, or portfolio piece? | MooN product |
| Q2 | Diagnostics only, or ECU flashing too? (Flashing ≈ 3× firmware work) | Diagnostics first, flashing at M9 |
| Q3 | PC USB only, or also Wi-Fi/BLE phone app? | USB first, Wi-Fi later |
| Q4 | Need J2534 pass-thru so existing PC tools work? | Not in v1 |
| Q5 | Which cars first? (Toyota/Hyundai = CAN + K-Line; BMW/VW new = DoIP) | CAN first, then DoIP, then K-Line |
| Q6 | Add 2nd classic CAN on native TWAI? (cheap — one extra transceiver) | ✅ **Test header only** (`J_CAN2`) — Ali, 2026-11-28 |
| Q7 | MCP2518FD + separate transceiver, or MCP251863 (2-in-1)? | MCP251863 (smaller, fewer parts) |
| Q8 | Final product name? | ✅ **S-ECU** — Ali, 2026-11-28 |
| Q9 | Enclosure? (3D-printed / off-the-shelf OBD shell) | Off-the-shelf OBD shell — PCB shape follows it |

---

## 10. Related projects (reuse patterns, not code blindly)

- **ECU_TESTER** (AL-AYED) — ESP32-S3, framed telemetry with CRC, monitor-only.
- **S-ECU dashboard simulator** — the old code in this repo (`git show s-ecu-dashboard-sim-final:…`). ESP32-S3 + WebSocket transport patterns.

---

## 11. Reference standards

ISO 15765-2 (ISO-TP) · ISO 14229 (UDS) · ISO 13400-2/-3 (DoIP) · ISO 14230 (KWP2000) · ISO 9141-2 (K-Line) · SAE J1962 (connector) · SAE J1979 (OBD PIDs) · ISO 11898 (CAN / CAN FD) · ISO 16750-2 (vehicle power transients) · ISO 7637-2 (electrical transients)

---

## Gemini second opinion (firm rule 33)
Gemini-allowed: YES (Ali, 2026-12-22)

---

## Firm automation (TON by Swiss)
Dashboard auto-syncs git commits (no manual import — pm-sync.json is retired):
@CLAUDE-md-sync-block.md

## Model picker
@model-picker.md
