# Bill of materials

Every part on a Qyverra FC v3, with the LCSC codes we order against.
Exported from the EasyEDA project on 27 August 2026.

`qyverra-fc-v3-bom.xlsx` sits next to this file if you want something you
can sort and filter, or hand straight to an assembly house.

## Processor and sensing

| Designator | Qty | Part | Manufacturer part | LCSC |
|---|---:|---|---|---|
| U1 | 1 | MPU-6050 | MPU-6050 | C24112 |
| U2 | 1 | ESPS3-32-WROOM-1-N16R8 | ESPS3-32-WROOM-1-N16R8 | C9900209626 |

## Power and charging

| Designator | Qty | Part | Manufacturer part | LCSC |
|---|---:|---|---|---|
| CB1,CP2 | 2 | 10uF | CA45-P-10V-10uF-K | C879894 |
| D12 | 1 | SS34 | SS34 | C2837271 |
| J1 | 1 | PZ254V-11-02P | PZ254V-11-02P | C492401 |
| Q5 | 1 | AO3401A | AO3401A | C347476 |
| SW4 | 1 | MSS12C02LS-HB2.0 | MSS12C02LS-HB2.0 | C3008584 |
| U11 | 1 | TP4056 | TP4056 | C725790 |
| U14 | 1 | HMIC5219-3.3YM5 | HMIC5219-3.3YM5 | C41381680 |
| U5 | 1 | USB-C-SMD-DIP_TYPEC-缩减引脚 | USB-C-SMD-DIP_TYPEC-缩减引脚 | C9900005364 |

## Motor drive

| Designator | Qty | Part | Manufacturer part | LCSC |
|---|---:|---|---|---|
| D8,D9,D10,D11 | 4 | SS34 | SS34 | C52023881 |
| MOTOR1,MOTOR2,MOTOR3,MOTOR4 | 4 | 2.54mm-2P ZZ-MS | 2.54mm-2P ZZ-MS | C5368799 |
| Q1,Q2,Q3,Q4 | 4 | SI2300 | SI2300 | C5224175 |
| R18,R19,R20,R21 | 4 | 10kΩ | 0402WGF1002TCE | C25744 |
| R29,R30,R31,R32 | 4 | 10Ω | FRC0402F10R0TS | C2906862 |

## Connectors and indicators

| Designator | Qty | Part | Manufacturer part | LCSC |
|---|---:|---|---|---|
| BOOT,RESET | 2 | TC-S3403-2.0-160G | TC-S3403-2.0-160G | C5372845 |
| CN1,CN2 | 2 | HY2.0-4P-WT | HY2.0-4P-WT | C722729 |
| D1,D13,D14 | 3 | TZ-P2-0603YGTCS1-0.6T | TZ-P2-0603YGTCS1-0.6T | C916074 |
| D2 | 1 | PSC-1608U50GC-G4 | PSC-1608U50GC-G4 | C22371298 |
| R34 | 1 | 470Ω | 0603WAF4700T5E | C23179 |
| R4,R17,R38 | 3 | 1kΩ | RC0402FR-071KL | C106235 |
| R5 | 1 | 1.2kΩ | GR0402J1K2TAG00 | C49653047 |
| RGB | 1 | WS2812B-MINI-V3/W | WS2812B-MINI-V3/W | C527089 |
| U12,U15 | 2 | 排母2.54mm 1X3pin | 排母2.54mm 1X3pin | C9900016709 |

## Passives

| Designator | Qty | Part | Manufacturer part | LCSC |
|---|---:|---|---|---|
| C1 | 1 | 10nF | CL05B103KB5NNNC | C15195 |
| C10,C15,C25,C26,C27,C28,C34 | 7 | 10uF | CL10A106MQ8NNNC | C1691 |
| C2,C11,C12,C13,C14,C17,C23,C24,C29,C30,C31,C36,C37 | 13 | 100nF | CL05B104KO5NNNC | C1525 |
| C3 | 1 | 10uF | TPSA106K016R1000 | C282116 |
| C32 | 1 | 2.2uF | GCM188R70J225KE22D | C126582 |
| C4 | 1 | 2.2nF | 0402B222K500NT | C1531 |
| C8,C9,C35 | 3 | 100nF | FCC0402B104K160AT | C5137468 |
| R1,R2,R3 | 3 | 4.7kΩ | 0402WGF4701TCE | C25900 |
| R13,R14 | 2 | 10kΩ | RC0402FR-0710KL | C60490 |
| R15,R16 | 2 | 5.1kΩ | RC-02W5101FT | C294638 |
| R33 | 1 | 100kΩ | 0402WGF1003TCE | C25741 |
| R35,R36,R37 | 3 | 100kΩ | 0603WAF1003T5E | C25803 |

**85 placements in total.**

## Substituting parts

Most of this is ordinary and you can swap it for whatever your supplier has.
Two exceptions worth knowing about:

- **MPU-6050.** The firmware talks to this specific sensor. A different IMU
  means writing a new driver, not changing a line.
- **SI2300.** These switch the motors straight from a 3.3 V GPIO. A MOSFET
  with a higher gate threshold will not turn fully on, will run hot, and
  will eventually let go. Check the part is rated for logic-level drive.
