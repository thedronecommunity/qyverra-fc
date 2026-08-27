/**
 * Motor control - 4x brushed via SI2300 MOSFETs
 * Arduino LEDC (ESP32-S3)
 *
 * X-quad (top view):
 *     FL (CCW)   FR (CW)
 *         \      /
 *          [FC]
 *         /      \
 *     RL (CW)    RR (CCW)
 *
 * Motor mixing (X-quad, props-in FL=CCW FR=CW RR=CCW RL=CW):
 *   FL = T - R + P + Y
 *   FR = T + R + P - Y
 *   RR = T + R - P + Y
 *   RL = T - R - P - Y
 * Yaw signs follow prop spin so reaction torque yaws the frame the
 * commanded direction. Must stay in sync with the inline mixer in the .ino.
 */

#pragma once

#include "config.h"

enum { MOT_FL = 0, MOT_FR = 1, MOT_RR = 2, MOT_RL = 3 };

static const uint8_t motor_pins[MOTOR_COUNT] = {
    PIN_MOTOR_FL, PIN_MOTOR_FR, PIN_MOTOR_RR, PIN_MOTOR_RL
};

class Motors {
public:
    void begin() {
        for (int i = 0; i < MOTOR_COUNT; i++) {
            ledcAttach(motor_pins[i], MOTOR_PWM_FREQ, MOTOR_PWM_BITS);
            ledcWrite(motor_pins[i], 0);
        }
        Serial.printf("[MOT] PWM %dHz on GPIO %d,%d,%d,%d\n",
                      MOTOR_PWM_FREQ,
                      PIN_MOTOR_FL, PIN_MOTOR_FR, PIN_MOTOR_RR, PIN_MOTOR_RL);
    }

    void set(const uint8_t vals[4]) {
        for (int i = 0; i < MOTOR_COUNT; i++) {
            ledcWrite(motor_pins[i], vals[i]);
        }
    }

    void stop() {
        for (int i = 0; i < MOTOR_COUNT; i++) {
            ledcWrite(motor_pins[i], 0);
        }
    }

    void mix(float throttle, float roll, float pitch, float yaw, uint8_t out[4]) {
        out[MOT_FL] = clampU8(throttle - roll + pitch + yaw);
        out[MOT_FR] = clampU8(throttle + roll + pitch - yaw);
        out[MOT_RR] = clampU8(throttle + roll - pitch + yaw);
        out[MOT_RL] = clampU8(throttle - roll - pitch - yaw);
    }

private:
    uint8_t clampU8(float v) {
        if (v < MOTOR_MIN) return MOTOR_MIN;
        if (v > MOTOR_MAX) return MOTOR_MAX;
        return (uint8_t)v;
    }
};
