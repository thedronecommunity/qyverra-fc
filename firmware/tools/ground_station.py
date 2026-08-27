#!/usr/bin/env python3
"""
Qyverra FC — WebSocket Ground Station (keyboard control)

This matches firmware/qyverra_fc/qyverra_fc.ino, which is WebSocket-only:
  - Connect to the "Qyverra_FC" WiFi AP (password drone12345)
  - Control channel: ws://192.168.4.1:81/
  - Binary control packet: 4x int16 little-endian = [throttle, yaw, roll, pitch],
    each scaled to +/-1000 (throttle 0..1000).
  - Commands are JSON text frames: {"cmd":"arm"}, {"cmd":"disarm"},
    {"cmd":"mode","val":0|1}

The firmware has a 500 ms control-link failsafe, so this script streams
packets continuously at SEND_HZ to keep the link alive.

Controls (keyboard):
  W/S     = pitch forward/back
  A/D     = roll left/right
  Q/E     = yaw left/right
  UP/DOWN = throttle up/down
  SPACE   = arm/disarm toggle
  M       = toggle rate/stabilize mode
  ESC     = emergency stop + quit

Requires: pip install keyboard websocket-client
"""

import json
import struct
import sys
import time

try:
    import keyboard  # pip install keyboard
except ImportError:
    print("Install keyboard module: pip install keyboard")
    sys.exit(1)

try:
    import websocket  # pip install websocket-client
except ImportError:
    print("Install websocket-client: pip install websocket-client")
    sys.exit(1)

FC_WS = "ws://192.168.4.1:81/"   # ESP32 AP, WebSocket control port
SEND_HZ = 50

# Stick magnitudes as fractions of full scale (firmware expects +/-1000)
THROTTLE_STEP = 20      # per loop, in 0..1000 units
STICK_VALUE = 300       # roll/pitch/yaw deflection in +/-1000 units


def build_packet(throttle, yaw, roll, pitch):
    """4x int16 little-endian: throttle, yaw, roll, pitch (firmware order)."""
    return struct.pack(
        "<hhhh",
        int(max(0, min(1000, throttle))),
        int(max(-1000, min(1000, yaw))),
        int(max(-1000, min(1000, roll))),
        int(max(-1000, min(1000, pitch))),
    )


def main():
    print("Qyverra FC WebSocket Ground Station")
    print("Connect to WiFi 'Qyverra_FC' (pass drone12345) first.")
    print("Controls: WASD=roll/pitch, QE=yaw, UP/DOWN=throttle, "
          "SPACE=arm, M=mode, ESC=quit")
    print(f"Connecting to {FC_WS} ...")

    try:
        ws = websocket.create_connection(FC_WS, timeout=5)
    except Exception as e:
        print(f"Connection failed: {e}")
        sys.exit(1)
    ws.settimeout(0.001)  # near-non-blocking; we don't need RX here
    print("Connected.\n")

    throttle = 0
    armed = False
    stabilize = True  # True = STAB (mode 1), False = RATE (mode 0)

    period = 1.0 / SEND_HZ

    try:
        while True:
            roll = pitch = yaw = 0

            if keyboard.is_pressed("w"):
                pitch = STICK_VALUE
            if keyboard.is_pressed("s"):
                pitch = -STICK_VALUE
            if keyboard.is_pressed("a"):
                roll = -STICK_VALUE
            if keyboard.is_pressed("d"):
                roll = STICK_VALUE
            if keyboard.is_pressed("q"):
                yaw = -STICK_VALUE
            if keyboard.is_pressed("e"):
                yaw = STICK_VALUE
            if keyboard.is_pressed("up"):
                throttle = min(1000, throttle + THROTTLE_STEP)
            if keyboard.is_pressed("down"):
                throttle = max(0, throttle - THROTTLE_STEP)

            if keyboard.is_pressed("space"):
                armed = not armed
                if not armed:
                    throttle = 0
                ws.send(json.dumps({"cmd": "arm" if armed else "disarm"}))
                time.sleep(0.3)  # debounce

            if keyboard.is_pressed("m"):
                stabilize = not stabilize
                ws.send(json.dumps({"cmd": "mode", "val": 1 if stabilize else 0}))
                time.sleep(0.3)

            if keyboard.is_pressed("esc"):
                throttle = 0
                armed = False
                try:
                    ws.send(json.dumps({"cmd": "disarm"}))
                    ws.send_binary(build_packet(0, 0, 0, 0))
                except Exception:
                    pass
                print("\nEmergency stop. Exiting.")
                break

            # Stream control packet (keeps the 500 ms failsafe satisfied)
            ws.send_binary(build_packet(throttle, yaw, roll, pitch))

            mode_str = "STAB" if stabilize else "RATE"
            arm_str = "\033[91mARMED\033[0m" if armed else "DISARMED"
            sys.stdout.write(
                f"\r {arm_str} | {mode_str} | "
                f"T:{throttle:4d} R:{roll:+4d} P:{pitch:+4d} Y:{yaw:+4d}   "
            )
            sys.stdout.flush()

            time.sleep(period)

    except KeyboardInterrupt:
        try:
            ws.send(json.dumps({"cmd": "disarm"}))
            ws.send_binary(build_packet(0, 0, 0, 0))
        except Exception:
            pass
        print("\nStopped.")
    finally:
        try:
            ws.close()
        except Exception:
            pass


if __name__ == "__main__":
    main()
