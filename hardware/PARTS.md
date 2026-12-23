# S-ECU: main parts, datasheets, references

Draft, 2026-12-22. Proposals until Ali approves them. No schematic yet (CLAUDE.md §0 rule 9).
LCSC codes and stock were read on 2026-12-22 from a third-party index of LCSC/JLC parts (jlcsearch). **Re-check on lcsc.com before ordering.**
"PDF" = datasheet is in `hardware/datasheets/`. "Missing" = not downloaded, so no value from it is confirmed.

## 1. Power path

```
OBD 16 → fuse → TVS → reverse diode → LMR38020 (→ 5 V) ┐
                                                        ├→ power mux → 5 V → TPS563201 → 3.3 V
USB-C 5 V ──────────────────────────────────────────────┘
```
5 V is needed on its own: the TCAN1044AV takes 5 V on VCC and 3.3 V on VIO.

## 2. Parts

| Block | Part | LCSC | Stock | Datasheet | Note |
|---|---|---|---|---|---|
| MCU | **ESP32-S3-WROOM-1-N16R2** | C2913205 | 4,874 | PDF | Changed from N16R8, see 3.1 |
| CAN FD controller | **MCP2518FDT-E/SL**, SOIC-14 | C626758 | 6,558 | PDF | See 3.2. Our driver already targets it |
| CAN FD transceiver | **TCAN1044AVDRQ1**, SOIC-8 | C3234993 | 736 | Missing | Small-pad version C3234119 has 43,455 |
| Ethernet | **W5500** | C32843 | 10,607 | PDF | 132 mA; 12.4 kΩ 1 % on EXRES1; 25 MHz crystal |
| Ethernet transformer | **H1102NLT** | C18584 | 149,024 | Missing | |
| K-Line | **E-L9637D013TR**, SO-8 | C153038 | 7,754 | PDF | Supply max 36 V, 40 V for 400 ms |
| 2nd CAN (J_CAN2) | **SN65HVD230DR** | C12084 | 47,475 | Missing | 3.3 V part, bench header only |
| 12 V → 5 V buck | **LMR38020SDDAR** | C3192337 | 11,365 | PDF | 4.2–80 V in, 2 A |
| 5 V → 3.3 V buck | **TPS563201DDCR** | C116592 | 16,677 | PDF (partly Chinese) | 4.5–17 V in, 3 A |
| 5 V power mux | **TPS2116DRLR** (or LM66200DRLR, C3235556) | C3235557 | 38,611 | Missing | Car or USB power |
| Input TVS | **SMCJ24A** | C2990094 | 1,570 | Missing | See 3.3 |
| CAN ESD | **PESD2CANFD24V-K** | C5278878 | 45,381 | Missing | |
| USB ESD | **USBLC6-2SC6** | C7519 | not read | PDF | Code from the firm ledger |
| K-Line relay | **G6K-2F-Y-TR DC5** | C47190 | 18,002 | Missing | 5 V coil + transistor + flyback diode |
| Crystal, MCP2518FD | 40 MHz 3225, XC32M4-40.000-F12NJDT | C2842282 | 20,571 | Missing | Load caps to calculate |
| Crystal, W5500 | 25 MHz 3225, NX3225SA-25MHz-STD-CSR-6 | C448646 | 5,516 | Missing | Load caps to calculate |
| OBD-II male plug, right angle | **Not chosen** | | | | No LCSC part found. Candidate: Attend 226A-1202, else Taobao link (rule 6) |
| Fuse, reverse diode, USB-C, pin 8 switch | **Not chosen** | | | | At schematic time |

## 3. Why some choices changed

1. **N16R8 → N16R2.** The N16R8 module is rated only to **65 °C** ambient; N16R2 to **85 °C** (WROOM-1 datasheet v1.8, Table 1-1). A parked car in summer can pass 65 °C. Cost: 2 MB PSRAM instead of 8 MB. It is quad PSRAM, so `sdkconfig.defaults` must change with it.
2. **MCP251863 → MCP2518FD + TCAN1044AV.** The index shows only 3 pcs of the 2-in-1 chip (VQFN); two web sources disagree on the SSOP version (C5226885: 2,063 or 132 pcs). The two-chip pair is well stocked.
3. **SMCJ24A, not a 30 or 33 V TVS.** The L9637 is the weakest part on the 12 V side: 40 V for 400 ms. The 24 V class clamps at 38.9 V (firm ledger, SMAJ24A). That leaves only about 1 V, so it must be calculated on the power sheet.

## 4. Must be settled before the Ethernet sheet (M2)

- **DoIP pair direction (BLOCKER).** Public sources agree on the pins: 3/11 = RX, 12/13 = TX, 8 = activation. None says whether RX is the car's or the tester's side. The W5500 **has no auto-MDIX** (datasheet §5.5.6), so a wrong guess may mean no link. Settle it with ISO 13400-3, or by measuring a BMW ENET cable (which RJ45 pin goes to OBD 3). CLAUDE.md §2.2 is an assumption until then.
- **Option 2 cars** use pins 1/9 instead of 3/11. v1 supports option 1 only (assumption).
- **Pin 8:** the tester applies +5 V and can sense the resistance from pin 8 to pin 5. The resistor value is not public; it is in ISO 13400-3.

## 5. Datasheets Ali needs to save

The makers' sites refuse automated downloads. Save into `hardware/datasheets/` with these names:

| File | Page |
|---|---|
| `tcan1044av-q1.pdf` | https://www.ti.com/product/TCAN1044AV-Q1 |
| `sn65hvd230.pdf` | https://www.ti.com/product/SN65HVD230 |
| `tps2116.pdf` | https://www.ti.com/product/TPS2116 |
| `h1102nl.pdf` | https://www.lcsc.com/product-detail/C18584.html |

Not tried yet: SMCJ24A, PESD2CANFD24V, G6K-2F-Y, both crystals.

## 6. References

- In `datasheets/`: ESP32-S3 hardware design guidelines (Espressif), WIZ850io schematic v1.1 (WIZnet's own W5500 circuit).
- DoIP pins: [python-doipclient](https://python-doipclient.readthedocs.io/en/latest/automotive_ethernet.html), [AutoPi](https://docs.autopi.io/developer_guides/setting-up-doip/)
- To buy or borrow: ISO 13400-3 (DoIP), SAE J1962 (plug size and pins)
