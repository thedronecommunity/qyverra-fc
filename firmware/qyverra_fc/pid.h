/**
 * PID controller with anti-windup
 */

#pragma once

struct PID {
    float kp, ki, kd;
    float integral;
    float prev_error;
    float i_limit;
    float out_limit;

    void init(float _kp, float _ki, float _kd, float _ilim, float _olim) {
        kp = _kp; ki = _ki; kd = _kd;
        i_limit = _ilim; out_limit = _olim;
        integral = 0; prev_error = 0;
    }

    float update(float setpoint, float measurement, float dt) {
        float error = setpoint - measurement;

        // P
        float p = kp * error;

        // I with anti-windup
        integral += error * dt;
        integral = constrain(integral, -i_limit, i_limit);
        float i = ki * integral;

        // D
        float d = 0;
        if (dt > 0) d = kd * (error - prev_error) / dt;
        prev_error = error;

        // Sum + clamp
        float out = p + i + d;
        return constrain(out, -out_limit, out_limit);
    }

    void reset() {
        integral = 0;
        prev_error = 0;
    }
};
