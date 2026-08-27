// config.h — Constants only. No structs, no globals, no functions.
#pragma once
#define IMU_ROTATION     0
// Axis-inversion flags consumed by imu.h::updateAttitude().
// Set to 1 if a given axis reads backwards after choosing IMU_ROTATION.
#define IMU_INVERT_ROLL  0
#define IMU_INVERT_PITCH 0
#define IMU_INVERT_YAW   0
#define PITCH_TRIM  0.0f
#define ROLL_TRIM   0.0f
// ======================== PIN MAP ========================
// Motors (from schematic)
#define PIN_MOTOR_FL    1    // top-left
#define PIN_MOTOR_FR    10   // top-right
#define PIN_MOTOR_RR    3    // bottom-right
#define PIN_MOTOR_RL    2    // bottom-left
#define MOTOR_COUNT     4
// I2C for MPU-6050
#define PIN_I2C_SDA     8
#define PIN_I2C_SCL     9
#define MPU6050_ADDR    0x68
// LEDs
#define PIN_LED_STATUS  48
#define PIN_LED_ERROR   48   // same pin if you only have one LED
#define PIN_LED_LINK    48   // same pin if you only have one LED
// Boot button
#define PIN_BOOT        0
// ======================== RGB LED (WS2812B) ==============
// Single addressable WS2812B on the "RGB" net -> GPIO48 (DIN).
#define PIN_RGB         48
#define STARTUP_DELAY_MS 10000   // wait this long after boot before IMU init
#define RGB_BLINK_MS    250      // blink half-period during startup/init
// ======================== BATTERY SENSE ==================
// VBAT --[R35 100k]--+--[R36 100k]-- GND ; midpoint -> GPIO7 (ADC1_CH6).
// Pin sees VBAT/2, so vbat = v_pin * BAT_DIVIDER.
#define PIN_BAT_SENSE   7
#define BAT_DIVIDER     2.0f     // (R35 + R36) / R36 = (100k+100k)/100k
#define BAT_CAL_SCALE   1.0f     // fine-trim: measured_vbat / reported_vbat
#define BAT_FILTER_A    0.05f    // EMA factor for ripple smoothing (0..1)
// Low-voltage handling (1S Li-ion). Warn on the UI below WARN; refuse to
// arm below MIN. Set both to 0 to disable. Tune to your cell chemistry.
#define BAT_WARN_V      3.5f
#define BAT_MIN_ARM_V   3.3f
// ======================== MOTOR PWM ======================
#define MOTOR_PWM_FREQ  1000
#define MOTOR_PWM_BITS  8
#define MOTOR_MAX       255
#define MOTOR_MIN       0
#define MOTOR_IDLE      25    // min spin when armed
// If 1, armed motors hold MOTOR_IDLE at zero throttle and no flying motor
// drops below idle (better air control, standard for quads). If 0, motors
// stop dead at zero throttle — safer on the bench / in workshops. Default 0.
#define MOTOR_IDLE_SPIN 0
// ======================== PID GAINS ======================
// Rate (inner loop)
#define PID_ROLL_KP     1.5f
#define PID_ROLL_KI     0.05f
#define PID_ROLL_KD     0.5f
#define PID_PITCH_KP    1.5f
#define PID_PITCH_KI    0.05f
#define PID_PITCH_KD    0.5f
#define PID_YAW_KP      2.0f
#define PID_YAW_KI      0.1f
#define PID_YAW_KD      0.3f
// Angle (outer loop)
#define PID_ANGLE_KP    4.0f
#define PID_ANGLE_KI    0.02f
#define PID_ANGLE_KD    0.5f
// ======================== LIMITS =========================
#define MAX_ANGLE_ROLL  30.0f    // degrees
#define MAX_ANGLE_PITCH 30.0f
#define MAX_RATE_ROLL   250.0f   // deg/s
#define MAX_RATE_PITCH  250.0f
#define MAX_RATE_YAW    200.0f
// ======================== TIMING =========================
#define PID_LOOP_US     2000     // 500 Hz
#define COMP_FILTER_ALPHA 0.98f
// ======================== SAFETY =========================
#define ARM_THROTTLE_MAX  30     // reject arm if throttle above this
#define FAILSAFE_TIMEOUT_MS 500  // ms without packets -> disarm
// ======================== DEBUG ==========================
// 1 = verbose serial logging (WS events, every command, arm decision with
// live values, periodic control-packet summary). Set 0 for quiet flight.
#define DEBUG_LOG       1
// ======================== WIFI ===========================
#define WIFI_SSID       "Qyverra_FC"
#define WIFI_PASS       "drone12345"
#define UDP_PORT        4210