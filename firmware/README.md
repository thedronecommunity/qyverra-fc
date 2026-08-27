# Firmware

The code that runs on the Qyverra FC v3. The board itself is in
[`../hardware`](../hardware), and the repository root has the
[overview](../README.md).

The board serves its own control page. You flash it over USB-C, join the WiFi
network it creates, open a browser, and fly it from two on-screen sticks. There
is no programmer and no ground station app to install.

---

## What it does

- Runs on both ESP32-S3 cores. The 500 Hz flight loop is pinned to core 1 and
  never shares with WiFi, which lives on core 0.
- Cascaded PID: an outer angle loop feeding an inner rate loop, with anti-windup
  on the integrator. Angle mode and rate mode, switchable in flight.
- MPU-6050 at ±500 °/s and ±4 g, with a complementary filter for attitude.
- Four brushed motor channels on hardware PWM at 1 kHz, 8 bit.
- A WS2812B status LED that tells you what state the board is in before you have
  connected anything to it.
- Battery voltage on the ADC, smoothed, with an arm block below 3.3 V.
- A 500 ms link failsafe that disarms if control packets stop arriving.

There is no barometer and no GPS on this hardware, so there is no altitude hold
and no position hold. Nothing in here pretends otherwise.

## Getting it flashed

You need the Arduino IDE with ESP32 board support, and one library:
**WebSockets by Markus Sattler**, from Tools → Manage Libraries.

1. Open `qyverra_fc/qyverra_fc.ino`. The other headers in that folder
   load with it.
2. Board: **ESP32S3 Dev Module**. Leave the defaults alone unless you know why
   you are changing them.
3. Hold **BOOT**, tap **RESET**, release **BOOT**. The board appears as a serial
   port.
4. Upload, then tap **RESET**.

Open the serial monitor at 115200 while it boots. It narrates every step and
tells you exactly where it stopped if something failed.

## Connecting

The board makes its own WiFi network. Defaults are in
[docs/wifi.md](docs/wifi.md), along with how to change them.

Short version: join **Qyverra_FC**, then open **http://192.168.4.1**.

## Before the first flight

Read [../hardware/docs/first-flight.md](../hardware/docs/first-flight.md)
before you put propellers on. It covers motor order, direction, and the checks
worth doing on a bare frame.

The status LED is worth learning first: [docs/status-led.md](docs/status-led.md).

## Documentation

| | |
|---|---|
| [docs/wifi.md](docs/wifi.md) | Network name, password, addresses, changing them |
| [docs/status-led.md](docs/status-led.md) | What each LED colour means |
| [docs/pinout.md](docs/pinout.md) | Which GPIO does what, and how to verify it |
| [docs/protocol.md](docs/protocol.md) | The WebSocket control and telemetry format |
| [docs/tuning.md](docs/tuning.md) | PID gains, limits, and how to change them safely |

## Repository layout

```
qyverra_fc/             the sketch. Folder name matches the .ino, as Arduino requires
  qyverra_fc.ino          main sketch, including the web UI it serves
  config.h                every tunable in one place. Start here.
  imu.h                   MPU-6050 driver and complementary filter
  pid.h                   PID with anti-windup
  motors.h                PWM output and the X-quad mixer
tools/ground_station.py the keyboard ground station, if you prefer that to a browser
attic/                  code kept for reference but not compiled. See attic/README.md
docs/                   the pages listed above
```

## Configuration

Almost everything you would want to change is a `#define` in
`qyverra_fc/config.h`. It is deliberately constants only, no logic, so
you can read the whole file in a minute and see what the firmware will do.

## Getting help

Ask in the community group rather than opening an issue for tuning questions.
See the [repository root](../README.md#getting-help).

## Licence

MIT, at the [repository root](../LICENSE). The hardware is CERN-OHL-P and
licensed separately.

