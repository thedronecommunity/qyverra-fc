# What the LED is telling you

There is one addressable RGB LED on the board. It is the fastest way to know
what state the firmware is in, and it works before you have connected anything.

| Colour | Meaning |
|---|---|
| Blinking blue | Startup hold. Ten seconds after power up, before the gyro is calibrated. Put the board down level and leave it alone. |
| Solid amber | IMU starting up, then calibrating. Still keep it still. |
| Solid green | IMU is up and calibrated. The board is working. |
| Solid red, forever | The IMU did not answer. The firmware has stopped here on purpose. |

## Blinking blue for ten seconds

This is not the board being slow. The gyro is about to measure its own zero
offset, and any movement during that window gets baked in as a permanent bias
that shows up as slow drift in flight.

Set the board down, level and still, and let the blue blinking finish before you
pick it up. If you moved it, power cycle and do it again. It is cheaper than
chasing a drift you introduced yourself.

The length of that window is `STARTUP_DELAY_MS` in `config.h` if you want it
shorter.

## Solid red

The firmware could not talk to the MPU-6050 over I2C, so it stops rather than
carrying on without attitude data. Things worth checking, in order:

1. Serial monitor at 115200. It prints where it failed.
2. Solder joints on the IMU. It is a QFN with a ground pad underneath, and a dry
   joint on SDA or SCL looks fine and works never.
3. Whether the 3.3 V rail is actually at 3.3 V.

A board that shows solid red has not started its WiFi, so there will be no
network to connect to either. That is the same fault, not a second one.
