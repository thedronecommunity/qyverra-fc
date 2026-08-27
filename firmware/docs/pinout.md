# Pinout

GPIO numbers as the firmware uses them. These come from
`qyverra_fc/config.h`, which is the file to trust if this page and the
code ever disagree.

## Motors

| Position | GPIO | Prop direction |
|---|---|---|
| Front left | 1 | CCW |
| Front right | 10 | CW |
| Rear right | 3 | CCW |
| Rear left | 2 | CW |

X quad, props in. Output is hardware PWM at 1 kHz, 8 bit, so 0 to 255.

## Sensors and everything else

| What | GPIO |
|---|---|
| I2C SDA (MPU-6050) | 8 |
| I2C SCL (MPU-6050) | 9 |
| Battery sense | 7 |
| WS2812B status LED | 48 |
| BOOT button | 0 |

The MPU-6050 answers at I2C address `0x68`.

## A warning about the schematic

The EasyEDA netlist lists connections as `U2.39`, `U2.38` and so on. **Those are
physical pin numbers on the WROOM module, not GPIO numbers.** Physical pin 39 is
GPIO1, physical pin 38 is GPIO2, physical pin 15 is GPIO3, physical pin 18 is
GPIO10.

Reading them as GPIO numbers gives you a pinout that looks plausible and is
completely wrong. It has caught us out, which is why this note exists.

## Battery sense maths

`VBAT` goes through two 100 kΩ resistors to ground, and GPIO7 reads the
midpoint. So the pin sees half the pack voltage, and the firmware multiplies by
`BAT_DIVIDER`, which is 2.0.

The ADC runs at 11 dB attenuation, giving roughly 0 to 3.1 V at the pin, so up
to about 6.2 V of pack. Fine for 1S.

If the reported voltage is consistently off, measure the pack with a multimeter
and put the ratio into `BAT_CAL_SCALE` rather than adjusting anything else.
