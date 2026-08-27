# Hardware

The Qyverra FC v3 board: schematic, EasyEDA project and bill of materials.

40 x 40 mm, ESP32-S3, MPU-6050, four brushed motor channels. The code that runs
on it is in [`../firmware`](../firmware), and the repository root has the
[overview](../README.md).

---

## What is on it

**Processing and sensing**

- ESP32-S3-WROOM-1-N16R8. Two cores, 16 MB flash, 8 MB PSRAM, WiFi and BLE.
- MPU-6050 six axis IMU on I2C, with its interrupt line wired to the ESP32 so
  the firmware can be woken by the sensor instead of polling it.

**Motors**

- Four brushed channels. Each one is an SI2300 N-channel MOSFET driven straight
  from a GPIO through a 10 Ω gate resistor, with a 10 kΩ pulldown so the motor
  cannot twitch while the ESP32 is still booting.
- An SS34 Schottky across each channel to catch the flyback when the motor
  switches off.
- Motors land on 2.54 mm two pin headers, one per channel.

**Power**

- 1S LiPo in through a two pin header.
- USB-C charging via a TP4056, with red and green LEDs for charging and done.
- HMIC5219 3.3 V LDO for the logic rail, switched by an AO3401A on the high
  side and a slide switch.
- A 100 kΩ / 100 kΩ divider from the battery into an ADC pin, so the firmware
  can see the pack voltage.

**Everything else**

- Two HY2.0 four pin connectors breaking out a UART, 3.3 V and ground.
- Two three pin servo headers.
- A WS2812B addressable RGB LED for status.
- BOOT and RESET buttons.

## What is deliberately not on it

No barometer. No GPS. No SD card and no blackbox logging. There is no SPI bus at
all, and exactly one device sits on I2C.

**That means no altitude hold and no position hold.** This is an angle and rate
mode board. If you need the aircraft to keep its own height or its own position,
this is the wrong board, and we would much rather you found that out here than
after it arrived.

## Pinout

GPIO numbers, matching [`../firmware/qyverra_fc/config.h`](../firmware/qyverra_fc/config.h).

| What | GPIO |
|---|---|
| Motor, front left | 1 |
| Motor, rear left | 2 |
| Motor, rear right | 3 |
| Motor, front right | 10 |
| I2C SDA (IMU) | 8 |
| I2C SCL (IMU) | 9 |
| IMU interrupt | 13 |
| Servo 1 | 42 |
| Servo 2 | 18 |
| Battery sense | 7 |
| WS2812B status LED | 48 |
| BOOT button | 0 |
| UART (CN1, CN2) | TXD0 / RXD0 |

**If you read the netlist yourself, be careful.** EasyEDA writes connections as
`U2.39`, `U2.38` and so on, and those are physical pin numbers on the WROOM
module, not GPIO numbers. Physical pin 39 is GPIO1, 38 is GPIO2, 15 is GPIO3,
18 is GPIO10. Reading them as GPIO gives a pinout that looks entirely plausible
and is wrong in every row. It caught us out once already.

Both HY2.0 connectors sit on the same UART, so you can plug into either, but not
into both with two devices that talk.

## What is in this repository

```
qyverra-fc-v3-easyeda-project.epro   the whole EasyEDA Pro project, schematic and PCB
schematic/qyverra-fc-v3-schematic.pdf   the schematic, if you just want to read it
bom/qyverra-fc-v3-bom.xlsx           bill of materials with LCSC part numbers
bom/README.md                        the same thing, readable on GitHub
pcb/                                 board files
gerbers/                             fabrication output, one zip per revision
docs/first-flight.md                 what to do the first time you power one up
docs/revisions.md                    what changed between board revisions
images/                              photos of the board
```

## Making your own

Open the `.epro` in EasyEDA Pro and you have the whole thing, schematic and
layout. The BOM has real LCSC codes, so you can paste it into an assembly quote
without looking anything up.

If you would rather not chase forty part numbers across three suppliers, we
build these in small batches and post them from Pune:
[thedronecommunity.com/store](https://thedronecommunity.com/store). That is
entirely optional. The design does not become less yours if you never spend a
rupee with us.

## Getting help

Ask in the community group rather than opening an issue for build questions.
See the [repository root](../README.md#getting-help).

## Licence

CERN-OHL-P v2. See [LICENSE](LICENSE). The firmware is MIT and licensed
separately, at the repository root.

<!-- CONFIRM BEFORE MAKING THE REPO PUBLIC. CERN-OHL-P is the permissive
     variant: anyone can make, sell and modify boards from these files without
     publishing their own changes. If you want derivatives kept open, use
     CERN-OHL-S instead, and change this line, the LICENSE file, and
     lib/opensource.ts on the website in one commit. -->
