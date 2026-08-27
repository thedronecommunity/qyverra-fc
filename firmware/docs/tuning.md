# Tuning

Every gain and limit lives in `qyverra_fc/config.h`. It is constants
only, no logic, so you can read the file end to end and know what the aircraft
will do.

## Do this on a bench first

Change one thing at a time and fly between changes. Two changes at once and you
have learned nothing about either.

Take the propellers off for anything that is not a small adjustment.

## The loops

There are two, nested. The angle loop reads how far the aircraft is tilted and
asks for a rotation rate. The rate loop reads how fast it is actually rotating
and drives the motors.

Tune the inner rate loop first. An angle loop sitting on top of a badly tuned
rate loop cannot be fixed by touching the angle gains.

### Rate loop

```c
#define PID_ROLL_KP     1.5f
#define PID_ROLL_KI     0.05f
#define PID_ROLL_KD     0.5f
```

Pitch matches roll on a symmetric X frame. Yaw is separate and usually wants
more P and no D.

- **Too little P**: soft, slow to respond, drifts away from what you asked.
- **Too much P**: fast oscillation you can hear as a buzz in the motors.
- **I** corrects steady error such as an off-centre battery. Too much makes it
  wallow after a stick input.
- **D** damps. Too much amplifies vibration and makes the motors hot.

### Angle loop

```c
#define PID_ANGLE_KP    4.0f
```

Higher is snappier back to level and more prone to overshoot past it.

## Limits

```c
#define MAX_ANGLE_ROLL  30.0f    // degrees
#define MAX_RATE_ROLL   250.0f   // deg/s
```

30 degrees is a sensible ceiling for learning. Raise it once the tune is good,
not before.

## Idle spin

```c
#define MOTOR_IDLE_SPIN 0
```

Shipped at 0, which means the motors stop dead at zero throttle. That is the
right default for a bench and for a room full of people at a workshop.

Set it to 1 and armed motors hold a slow idle instead. Better control in the
air, standard on most quads, and a good deal less friendly if you arm it while
holding it.

## IMU orientation

If the horizon in the UI moves the wrong way when you tilt the board, fix it
here rather than compensating with gains:

```c
#define IMU_ROTATION     0    // 0, 90, 180, 270
#define IMU_INVERT_ROLL  0
#define IMU_INVERT_PITCH 0
#define IMU_INVERT_YAW   0
```

Get this right on the bench. An inverted axis is a puzzle on a table and a crash
in the air.

`PITCH_TRIM` and `ROLL_TRIM` are for a frame that sits a degree or two off
level. They are not a substitute for a proper gyro calibration.

## Loop rate

```c
#define PID_LOOP_US     2000     // 500 Hz
```

500 Hz on core 1, with WiFi kept on core 0 so it cannot stall the flight loop.
Leave this alone unless you are certain.
