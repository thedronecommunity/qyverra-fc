# Revision history

## v3 — current

The board we fly and the one we post out. 40 x 40 mm, ESP32-S3, MPU-6050.

Added since v2:

- A WS2812B addressable RGB status LED, so the board can tell you what state it
  is in with a colour instead of a blink pattern nobody remembers.
- Two HY2.0 four pin connectors breaking out the UART with 3.3 V and ground, for
  a receiver or a telemetry radio without soldering to pads. Both sit on the
  same UART.
- A third indicator LED and extra decoupling.

## v2

Superseded. A different sensor set to v3.

<!-- TODO: worth a few honest lines. What was on it, and what made you move on.
     Note that the website spec sheet claimed a BMI270, a BMP388 and SD card
     blackbox logging for a while, and that description belongs to v2 rather
     than v3, so it is probably close to right for this entry. Confirm before
     writing it down. -->

## v1

The first attempt. There were power problems, and the root cause was never
established.

<!-- Write this one carefully. A draft of the store page once described a
     specific LDO enable fix on this board that had never actually happened,
     and it sat there looking authoritative. If the cause was never found, the
     honest sentence is that the cause was never found. That is a perfectly
     good thing to publish and it beats a tidy story that is not true. -->
