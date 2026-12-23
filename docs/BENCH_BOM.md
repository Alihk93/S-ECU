# S-ECU — Bench-test BOM (dev-kit phase, M4–M9)

Everything needed to build and test the firmware **before our own PCB exists**.
Buy by phase: **A** is needed now (M4), the rest can come later.
Pin wiring for A is in `firmware/components/board/include/board_pins.h`.

⚠️ ASSUMPTION: product names under "Example" are suggestions. What matters is the **Must have** column. Any board that meets it works.

## A. Needed now — M4 (CAN FD loopback + W5500 IP) and M5 (USB link)

| # | Qty | Item | Must have | Example | Why |
|---|---|---|---|---|---|
| A1 | 2 | ESP32-S3 dev board | **N16R8** (16 MB flash, 8 MB PSRAM), both USB ports (UART + native USB) | Espressif **ESP32-S3-DevKitC-1-N16R8** | Same chip as the final board. The 2nd one becomes a test "car node" (used with B2). |
| A2 | 1 | MCP2518FD CAN FD board | MCP2518FD (or MCP251863) **+ CAN FD transceiver on board**, **3.3 V logic**, INT pin broken out, **40 MHz crystal** (20 MHz OK, tell me), 120 Ω jumper | MikroE **MCP2518FD Click**. Needs **both 3.3 V and 5 V** (5 V for its CAN transceiver); set its logic jumper to **3.3 V**. Crystal and 120 Ω jumper not confirmed: check the board or its schematic | Our CAN FD controller. Same chip as the final design. |
| A3 | 1 | W5500 Ethernet module | W5500 **with RJ45 + magnetics**, 3.3 V, **INT and RST pins** broken out | WIZnet **WIZ850io** (W5500 + transformer + RJ45, 2.54 mm pins) | Ethernet for DoIP. |
| A4 | 2 | USB-C data cables | Data, not charge-only | — | Flash + logs, then the M5 PC link. |
| A5 | 1 set | Jumper wires | Female–female, **≤10 cm** (short wires keep 10 MHz SPI clean) | — | Breakout ↔ DevKit. |
| A6 | 1 | Ethernet cable + a router or PC port with DHCP | — | — | M4 done test: the W5500 gets an IP. |

## B. M6 — CAN on a real bus (UDS: VIN, DTCs)

| # | Qty | Item | Must have | Example | Why |
|---|---|---|---|---|---|
| B1 | 1 | USB CAN FD adapter (bus sniffer) | **CAN FD** support, works on Linux (SocketCAN) | **CANable 2.0** (budget) or PEAK **PCAN-USB FD** (pro) | See what really goes on the wire. Without it, debugging is guessing. |
| B2 | 2 | 3.3 V classic CAN transceiver module | SN65HVD230 / TCAN1042, **3.3 V** | "SN65HVD230 CAN module" | One for our `J_CAN2` TWAI channel, one for the 2nd DevKit node. |
| B3 | 4 | 120 Ω resistor, ¼ W | — | — | Bus termination: one at each end of the bench bus. |
| B4 | 2 m | Twisted-pair wire | — | Cat5 offcut | CAN-H / CAN-L bus. |
| B5 | 1 | OBD-II **male** plug breakout, screw terminals | All 16 pins out | "OBD2 16-pin male breakout" | Plugs into a car; our dev kit wires to its terminals. |
| B6 | 1 | OBD-II **female** socket breakout, screw terminals | All 16 pins out | "OBD2 16-pin female breakout" | Bench "car": wire a bench ECU + 12 V into it. |
| B7 | 1 | Bench ECU (CAN, UDS) | Same brand as the first target cars (plan Q5) | Junkyard engine or body ECU + its pinout | **Test target. Never test flashing on a real car first.** |

## C. M7 — DoIP (Ethernet to the car)

| # | Qty | Item | Must have | Example | Why |
|---|---|---|---|---|---|
| C1 | 1 | Access to a DoIP car | BMW F/G-series, newer VW group, or Volvo SPA | — | M7 done test: read the VIN over DoIP. |
| C2 | 1 | 3.3 V-trigger 1-channel relay module | Contact rated ≥1 A at 30 V DC | "1-ch relay module, 3.3 V" | Bench stand-in for the DoIP activation switch on OBD pin 8. |
| C3 | 1 | 510 Ω resistor, ½ W | — | — | Activation line pull-up (from the ISO 13400-3 option 1 assumption, check before use). |

## D. M8 — K-Line (KWP2000)

| # | Qty | Item | Must have | Example | Why |
|---|---|---|---|---|---|
| D1 | 2 | **L9637D** K-Line transceiver (SO-8) | Genuine ST part | — | ESP UART ↔ 12 V K-Line. |
| D2 | 2 | SO-8 to DIP adapter boards | — | — | Use the L9637D on a breadboard. |
| D3 | 2 | 510 Ω resistor, ½ W | — | — | K-Line pull-up to 12 V. |
| D4 | 1 | 3.3 V-trigger 1-channel relay module | Same as C2 | — | K-Line isolation from OBD pin 7. |
| D5 | 1 | K-Line bench ECU or older car | KWP2000 (ISO 14230), ~1999–2008 | Junkyard ECU + pinout | M8 done test. |
| D6 | 5 | 100 nF ceramic capacitors | 50 V | — | Decoupling on the 12 V side. |

## E. Power and battery monitor (all phases)

| # | Qty | Item | Must have | Example | Why |
|---|---|---|---|---|---|
| E1 | 1 | Bench power supply | 0–30 V, **≥3 A**, adjustable **current limit** | Any lab PSU | Feeds the bench ECU + K-Line side. Start at 0.5 A limit. |
| E2 | 1 | Car battery charger / maintainer | Holds **13.0–14.5 V** under load | — | Required for any flashing test on a car (§7: refuse below 12.5 V). |
| E3 | 1 each | 100 kΩ and 15 kΩ resistors (1 %) | — | — | VBAT divider for the ADC: 18 V → 2.35 V, safe for the S3 ADC. |
| E4 | 1 | Breadboard (full size) | — | — | — |

## F. Tools

| # | Qty | Item | Must have | Example | Why |
|---|---|---|---|---|---|
| F1 | 1 | Logic analyzer | **≥100 MS/s** to read 10 MHz SPI (or we slow SPI to 1 MHz for debug) | DSLogic Plus | SPI and K-Line timing. A 24 MHz cheap one only works with slowed-down SPI. |
| F2 | 1 | Multimeter | — | — | Rails, bus voltages. |
| F3 | 1 | ESP-Prog (optional) | — | Espressif ESP-Prog | JTAG debugging (your VS Code is already set up for it). |

## Minimum to start right now

**A1 ×1, A2, A3, A4, A5, A6** — with these I can finish and prove M4. B1 is the next most useful buy.
