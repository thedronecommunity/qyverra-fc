# Connecting to the board

The board does not join your WiFi. It creates its own network and serves the
control page itself, so it works on a field with no internet.

## Defaults

| | |
|---|---|
| Network name | `Qyverra_FC` |
| Password | `drone12345` |
| Control page | http://192.168.4.1 |
| WebSocket | `ws://192.168.4.1:81/` |

Join the network, wait for your phone to stop complaining that there is no
internet on it, then open the address in any browser. Nothing to install.

## Telling two boards apart

Every board ships with the same network name, so on a bench with three of them
you will see three copies of `Qyverra_FC` and no way to tell which is which.

If you are going to have more than one in a room, change the name. It is one
line in `qyverra_fc/config.h`:

```c
#define WIFI_SSID   "Qyverra_FC"
#define WIFI_PASS   "drone12345"
```

Reflash after changing it. The password must be at least 8 characters or the
access point will refuse to start and you will get a board with no network at
all.

## The password is not a secret

`drone12345` is printed in this file, in the manual, and in every copy of the
firmware on GitHub. Treat it as a default to be changed, not as security. Anyone
within WiFi range who knows it can connect to your aircraft.

Change it before you fly anywhere public. The board holds no personal data, but
the person connected to it can command the motors.

## If you cannot see the network

- Give it time. The board holds off for ten seconds after power up so it can
  settle level for the gyro calibration. The LED blinks blue through this.
- Check the serial monitor at 115200. It prints the network name and IP address
  once the access point is up.
- The transmit power is set deliberately low, at 13 dBm, to keep noise down.
  Range is short. Stand closer.
- If the LED is solid red, the IMU did not start and the board halted before it
  reached the WiFi stage. See [status-led.md](status-led.md).
