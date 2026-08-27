# Powering one up for the first time

For someone holding the board who has not flown it yet. Read it once through
before you connect anything.

## Before the battery goes anywhere near it

**Take the propellers off.** Not after the first test. Now.

Check with a multimeter which battery lead is positive. There is no reverse
polarity protection on the battery input. Connect it backwards and the board is
dead, and that is not something a replacement covers. It takes ten seconds and
it is the most common way people destroy one of these.

## 1. Power on

Slide the switch on. The RGB LED should start blinking blue.

**Put the board down flat and leave it alone for ten seconds.** The blue blink
is the firmware waiting so the gyro can measure its own zero offset while the
board is still. Move it during this window and the error gets baked in as a
permanent bias, which shows up later as slow drift you will spend an evening
chasing.

Then, in order:

| LED | What is happening |
|---|---|
| Blinking blue | Ten second settling hold. Do not touch it. |
| Solid amber | IMU starting, then calibrating. Still keep it still. |
| Solid green | IMU up and calibrated. Board is ready. |
| Solid red, forever | The IMU did not answer. It has stopped on purpose. |

Green means you are good. If you get red, plug in USB and open a serial monitor
at 115200; the firmware prints exactly where it stopped. The usual cause is a
solder joint on the IMU, which is a QFN with a pad underneath and can look
perfect while connecting nothing.

## 2. Charging

USB-C charges the pack. Red LED means charging, green means done. This is the
TP4056's own indicator, separate from the RGB status LED.

Do not fly it while it is charging. Charge, unplug, then fly.

## 3. Connect to it

The board makes its own WiFi network.

| | |
|---|---|
| Network | `Qyverra_FC` |
| Password | `drone12345` |
| Address | http://192.168.4.1 |

Join it, ignore your phone's warning about no internet, and open that address.
Nothing to install.

Every board ships with the same network name, so if you have two on the bench,
change one. It is one line in [`../../firmware/qyverra_fc/config.h`](../../firmware/qyverra_fc/config.h).

## 4. Motors, still with no propellers

Check two things per motor: that the one you asked for is the one that moved,
and that it turns the right way.

Layout is X quad, seen from above with the front away from you:

```
    Front left          Front right
      GPIO 1              GPIO 10
        \                  /
              [ board ]
        /                  \
    Rear left           Rear right
      GPIO 2              GPIO 3
```

If a motor spins backwards, swap its two wires. That is the whole fix for a
brushed motor.

## 5. Check the IMU

Tilt the board and watch the horizon on the page. It should follow you. If an
axis moves the wrong way, fix it now with `IMU_ROTATION` and the `IMU_INVERT_*`
flags in `../../firmware/qyverra_fc/config.h`. Mildly confusing on a table, a
crash in the air.

## 6. Arming

The board will refuse to arm unless the throttle is right down and the battery
is at 3.3 V or above. If it refuses, the serial log says which of the two
stopped it and what the value was.

Once armed, the aircraft disarms itself if control packets stop arriving for
half a second. So if your phone drops the WiFi, the motors stop.

By default the motors stop dead at zero throttle rather than holding an idle
spin. That is the safer setting and it is what ships.

## 7. Propellers on

Only when everything above has been checked.

Props in: front left and rear right turn counter-clockwise, front right and rear
left turn clockwise. Get this wrong and it will fight you rather than lift.

First hover should be low, over grass, outdoors if you can, and with a clear
route to the disarm button.

## When something goes wrong

Post in the community group with what you saw, what you had just done, and a
photo if there is anything to see. Somebody has almost certainly had it happen.
