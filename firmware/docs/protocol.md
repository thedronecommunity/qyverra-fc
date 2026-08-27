# Control protocol

Everything goes over one WebSocket at `ws://192.168.4.1:81/`. The board also
serves the control page over plain HTTP on port 80, but that is just the page.

## Sticks

Binary frames, four little-endian `int16` values in this order:

```
throttle, yaw, roll, pitch
```

Throttle runs 0 to 1000. The other three run -1000 to +1000.

Send these continuously. The firmware disarms if nothing arrives for 500 ms, so
a client that only sends on change will trip the failsafe the moment you stop
moving the sticks. `tools/ground_station.py` streams at a fixed rate for exactly
this reason.

## Commands

JSON text frames:

```json
{"cmd": "arm"}
{"cmd": "disarm"}
{"cmd": "mode", "val": 1}
```

`mode` takes 1 for angle mode and 0 for rate mode.

## Arming

The board refuses to arm unless both of these are true:

- Throttle is at or below 30 out of 1000. Effectively, sticks down.
- Battery is at or above 3.3 V.

A rejected arm is not silent. The serial log prints which condition failed and
the live value that failed it, so you are not guessing.

Both thresholds are `ARM_THROTTLE_MAX` and `BAT_MIN_ARM_V` in `config.h`.

## Telemetry

The board pushes JSON back roughly every 100 ms with attitude, battery voltage
and armed state. The browser UI uses this to keep its own display honest: if the
firmware says disarmed, the page shows disarmed, whatever the page thought
before.

## Failsafe

While armed, 500 ms with no control frame disarms the aircraft. This is not
configurable at runtime on purpose. It is `FAILSAFE_TIMEOUT_MS` in `config.h` if
you need to change it, and you should have a good reason.

## Writing your own client

`tools/ground_station.py` is about 150 lines and does the whole thing: connect,
stream sticks at a fixed rate, send arm and disarm, handle the failsafe. It is
the shortest complete reference for this protocol.
