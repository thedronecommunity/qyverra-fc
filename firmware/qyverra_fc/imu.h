/**
 * MPU-6050 driver for the Qyverra FC (Arduino / Wire.h)
 *
 * Handles init, calibration, raw reads, complementary filter.
 * Rotation is configurable via IMU_ROTATION in config.h
 *
 * NOTE: Wire.h is NOT thread-safe on ESP32. All I2C access
 * must happen from a single core. This driver is called from
 * core 1 (flight loop) only — do not call from loop()/core 0
 * after setup() completes.
 */

#pragma once

#include <Wire.h>
#include "config.h"

// ---------- Data types ----------

struct IMUData {
    float gx, gy, gz;   // deg/s (board frame, offset-corrected)
    float ax, ay, az;    // g (board frame)
};

struct Attitude {
    float roll;          // degrees
    float pitch;         // degrees
    float yaw_rate;      // deg/s (no mag, can't integrate heading)
};

// ---------- MPU registers ----------

#define REG_PWR_MGMT_1    0x6B
#define REG_SMPLRT_DIV    0x19
#define REG_CONFIG         0x1A
#define REG_GYRO_CONFIG    0x1B
#define REG_ACCEL_CONFIG   0x1C
#define REG_INT_ENABLE     0x38
#define REG_ACCEL_XOUT_H   0x3B
#define REG_WHO_AM_I       0x75

// Gyro FS_SEL=1 -> +/-500 dps -> 65.5 LSB/dps
#define GYRO_SCALE   (1.0f / 65.5f)
// Accel AFS_SEL=1 -> +/-4g -> 8192 LSB/g
#define ACCEL_SCALE  (1.0f / 8192.0f)

// ---------- Rotation options ----------
// Set IMU_ROTATION in config.h to one of these:
//   0   = No rotation (IMU X = Board X, IMU Y = Board Y)
//   90  = CW 90°  (board_x = -imu_y, board_y = imu_x)
//   180 = CW 180° (board_x = -imu_x, board_y = -imu_y)
//   270 = CW 270° (board_x = imu_y,  board_y = -imu_x)

#ifndef IMU_ROTATION
#define IMU_ROTATION 0
#endif

// ---------- Class ----------

class MPU6050 {
public:
    float gyro_off_x = 0, gyro_off_y = 0, gyro_off_z = 0;
    float accel_off_x = 0, accel_off_y = 0, accel_off_z = 0;
    Attitude att = {0, 0, 0};

    bool begin() {
        Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, 400000);

        // Check WHO_AM_I
        uint8_t who = readReg(REG_WHO_AM_I);
        if (who != 0x68 && who != 0x98) {
            Serial.printf("[IMU] WHO_AM_I mismatch: 0x%02X\n", who);
            return false;
        }
        Serial.printf("[IMU] WHO_AM_I: 0x%02X\n", who);

        writeReg(REG_PWR_MGMT_1, 0x01);   // wake, PLL X-gyro
        delay(100);
        writeReg(REG_SMPLRT_DIV, 0x01);   // 500 Hz sample rate
        writeReg(REG_CONFIG, 0x03);         // DLPF 44 Hz
        writeReg(REG_GYRO_CONFIG, 0x08);   // +/-500 dps
        writeReg(REG_ACCEL_CONFIG, 0x08);  // +/-4g
        writeReg(REG_INT_ENABLE, 0x00);    // no interrupts

        Serial.printf("[IMU] Init OK: +/-500dps, +/-4g, DLPF=44Hz, ROT=%d\n", IMU_ROTATION);
        return true;
    }

    void calibrate(uint16_t samples = 1000) {
        float sx = 0, sy = 0, sz = 0;
        float sax = 0, say = 0, saz = 0;
        gyro_off_x = gyro_off_y = gyro_off_z = 0;
        accel_off_x = accel_off_y = accel_off_z = 0;

        Serial.printf("[IMU] Calibrating (%d samples)...\n", samples);

        IMUData d;
        for (uint16_t i = 0; i < samples; i++) {
            read(d);
            sx += d.gx;
            sy += d.gy;
            sz += d.gz;
            sax += d.ax;
            say += d.ay;
            saz += d.az;
            delay(2);
        }

        gyro_off_x = sx / samples;
        gyro_off_y = sy / samples;
        gyro_off_z = sz / samples;

        accel_off_x = sax / samples;
        accel_off_y = say / samples;
        accel_off_z = (saz / samples) - 1.0f;  // subtract 1g (gravity)

        Serial.printf("[IMU] Gyro offsets: %.2f, %.2f, %.2f\n",
                      gyro_off_x, gyro_off_y, gyro_off_z);
        Serial.printf("[IMU] Accel offsets: %.4f, %.4f, %.4f\n",
                      accel_off_x, accel_off_y, accel_off_z);
    }

    bool read(IMUData &d) {
        Wire.beginTransmission(MPU6050_ADDR);
        Wire.write(REG_ACCEL_XOUT_H);
        if (Wire.endTransmission(false) != 0) return false;
        if (Wire.requestFrom((uint8_t)MPU6050_ADDR, (uint8_t)14) != 14) return false;

        uint8_t buf[14];
        for (int i = 0; i < 14; i++) buf[i] = Wire.read();

        int16_t raw_ax = (int16_t)((buf[0]  << 8) | buf[1]);
        int16_t raw_ay = (int16_t)((buf[2]  << 8) | buf[3]);
        int16_t raw_az = (int16_t)((buf[4]  << 8) | buf[5]);
        int16_t raw_gx = (int16_t)((buf[8]  << 8) | buf[9]);
        int16_t raw_gy = (int16_t)((buf[10] << 8) | buf[11]);
        int16_t raw_gz = (int16_t)((buf[12] << 8) | buf[13]);

        // Scale to physical units (IMU frame)
        float imu_ax = raw_ax * ACCEL_SCALE;
        float imu_ay = raw_ay * ACCEL_SCALE;
        float imu_az = raw_az * ACCEL_SCALE;
        float imu_gx = raw_gx * GYRO_SCALE;
        float imu_gy = raw_gy * GYRO_SCALE;
        float imu_gz = raw_gz * GYRO_SCALE;

        // Apply board rotation
#if IMU_ROTATION == 270
        d.ax =  imu_ay;   d.ay = -imu_ax;  d.az = imu_az;
        d.gx =  imu_gy;   d.gy = -imu_gx;  d.gz = imu_gz;
#elif IMU_ROTATION == 180
        d.ax = -imu_ax;   d.ay = -imu_ay;  d.az = imu_az;
        d.gx = -imu_gx;   d.gy = -imu_gy;  d.gz = imu_gz;
#elif IMU_ROTATION == 90
        d.ax = -imu_ay;   d.ay =  imu_ax;  d.az = imu_az;
        d.gx = -imu_gy;   d.gy =  imu_gx;  d.gz = imu_gz;
#else // 0 — no rotation
        d.ax = imu_ax;    d.ay = imu_ay;   d.az = imu_az;
        d.gx = imu_gx;    d.gy = imu_gy;   d.gz = imu_gz;
#endif

        // Apply gyro offset correction AFTER rotation
        d.gx -= gyro_off_x;
        d.gy -= gyro_off_y;
        d.gz -= gyro_off_z;

        // Apply accel offset correction AFTER rotation
        d.ax -= accel_off_x;
        d.ay -= accel_off_y;
        d.az -= accel_off_z;

        return true;
    }

    void updateAttitude(const IMUData &d, float dt) {
        float accel_roll = atan2f(d.ay, d.az) * RAD_TO_DEG;
        float accel_pitch = atan2f(-d.ax, sqrtf(d.ay * d.ay + d.az * d.az)) * RAD_TO_DEG;

#if IMU_INVERT_ROLL
        accel_roll = -accel_roll;
        float gx_use = -d.gx;
#else
        float gx_use = d.gx;
#endif

#if IMU_INVERT_PITCH
        accel_pitch = -accel_pitch;
        float gy_use = -d.gy;
#else
        float gy_use = d.gy;
#endif

        att.roll  = COMP_FILTER_ALPHA * (att.roll  + gx_use * dt) + (1.0f - COMP_FILTER_ALPHA) * accel_roll;
        att.pitch = COMP_FILTER_ALPHA * (att.pitch + gy_use * dt) + (1.0f - COMP_FILTER_ALPHA) * accel_pitch;

#if IMU_INVERT_YAW
        att.yaw_rate = -d.gz;
#else
        att.yaw_rate = d.gz;
#endif
    }

    // Call this from a test sketch to determine correct rotation
    void printDebug(const IMUData &d) {
        Serial.printf("Roll: %6.1f  Pitch: %6.1f  |  gx: %6.1f  gy: %6.1f  gz: %6.1f  |  ax: %5.2f  ay: %5.2f  az: %5.2f\n",
            att.roll, att.pitch, d.gx, d.gy, d.gz, d.ax, d.ay, d.az);
    }

private:
    void writeReg(uint8_t reg, uint8_t val) {
        Wire.beginTransmission(MPU6050_ADDR);
        Wire.write(reg);
        Wire.write(val);
        Wire.endTransmission();
    }

    uint8_t readReg(uint8_t reg) {
        Wire.beginTransmission(MPU6050_ADDR);
        Wire.write(reg);
        Wire.endTransmission(false);
        Wire.requestFrom((uint8_t)MPU6050_ADDR, (uint8_t)1);
        return Wire.read();
    }
};