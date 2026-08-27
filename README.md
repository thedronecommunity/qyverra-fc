# Qyverra FC

An open source flight controller for small brushed quadcopters, built by
[The Drone Community](https://thedronecommunity.com).

It is 40 x 40 mm, runs an ESP32-S3, and you fly it from a web page the board
serves itself. No programmer to flash it, no ground station app to install, and
no part of it you are not allowed to look at.

Everything is in this one repository. The board is in `hardware/`, the code is
in `firmware/`, and neither is much use without the other.

---

## Why this exists

In 2024 a few of us started a WhatsApp group because we had nobody to ask about
this stuff. Past the first few hundred members, one question kept coming back
that none of us could answer. It was always some version of *why did my board
just do that*. Not a wiring mistake, not a setting anyone had missed. The flight
controller itself, behaving in a way nobody could explain, because nobody
outside the factory had ever seen inside it.

So we drew our own. This is the third attempt at it, and it is the one we fly.

## Where to start

| I want to | Go here |
|---|---|
| Know what the board is made of | [hardware/README.md](hardware/README.md) |
| Flash it and get it flying | [firmware/README.md](firmware/README.md) |
| Power one up for the first time | [hardware/docs/first-flight.md](hardware/docs/first-flight.md) |
| Understand a colour the LED is showing | [firmware/docs/status-led.md](firmware/docs/status-led.md) |
| Connect to its WiFi | [firmware/docs/wifi.md](firmware/docs/wifi.md) |
| Change the tuning | [firmware/docs/tuning.md](firmware/docs/tuning.md) |
| Write my own controller | [firmware/docs/protocol.md](firmware/docs/protocol.md) |

If you have a board in your hand right now and want it in the air, read
[first-flight.md](hardware/docs/first-flight.md) before anything else. It starts
with the two things that most often destroy a board on day one.

## What it is

- ESP32-S3-WROOM-1-N16R8. Two cores, WiFi and BLE.
- MPU-6050 six axis IMU on I2C.
- Four brushed motor channels on hardware PWM, with flyback protection.
- 1S LiPo in, USB-C charging through a TP4056.
- Two servo headers, two HY2.0 connectors breaking out a UART, and a WS2812B
  status LED.
- 40 x 40 mm.

The firmware runs a 500 Hz cascaded PID pinned to core 1, with WiFi on core 0 so
it cannot stall the flight loop. Angle mode and rate mode, a browser UI with two
on-screen sticks, and a 500 ms link failsafe.

## What it is not

No barometer. No GPS. No SD card and no blackbox logging. There is no SPI bus at
all, and exactly one device on I2C.

**So there is no altitude hold and no position hold.** This is an angle and rate
mode board.

It is also brushed only. There are no ESC outputs anywhere on it, it does not
run Betaflight or INAV, and it is the wrong board for a 5 inch FPV quad. We
would much rather you found that out here than after ordering one.

## Building your own

Open `hardware/qyverra-fc-v3-easyeda-project.epro` in EasyEDA Pro and you have
the whole thing, schematic and layout. The bill of materials has real LCSC
codes, so you can paste it into an assembly quote without looking anything up.

If you would rather not chase forty part numbers across three suppliers, we
build these in small batches and post them from Pune:
[thedronecommunity.com/store](https://thedronecommunity.com/store). That is
entirely optional. The design does not become less yours if you never spend a
rupee with us.

## Getting help

For build and tuning questions, ask in the community group rather than opening
an issue. There are around 1,100 people in there across Pune, Bangalore, Mumbai
and Hyderabad, and somebody has usually hit your problem already.

Issues here are the right place for hardware bugs, firmware bugs, and
documentation that is wrong or unclear. Documentation fixes are as welcome as
code.

- Community: [thedronecommunity.com](https://thedronecommunity.com)
- Contributing: [CONTRIBUTING.md](CONTRIBUTING.md)

## Licence

Two licences, because the two halves are different kinds of thing.

- **Firmware** is MIT. See [LICENSE](LICENSE).
- **Hardware** is CERN-OHL-P v2. See [hardware/LICENSE](hardware/LICENSE).

Both are permissive. You can build these boards, sell them, and modify either
half without publishing your changes.

<!-- CONFIRM BOTH BEFORE MAKING THE REPO PUBLIC. If you would rather have
     changes contributed back, the reciprocal equivalents are GPL-3.0 for the
     firmware and CERN-OHL-S for the hardware. Changing your mind after people
     have forked it is close to impossible, so decide now. -->
