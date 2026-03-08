/**
 * @file config.h
 * @brief UCAV Flight Controller Configuration Parameters
 */

#ifndef CONFIG_H
#define CONFIG_H

/* ===== System Configuration ===== */
#define SYSTEM_NAME "UCAV-EVO-001"
#define SYSTEM_ID 42
#define FIRMWARE_VERSION 1.0f

/* ===== Flight Control Rates (Hz) ===== */
#define CONTROL_RATE_FAST 400    /* Attitude control and motor output */
#define CONTROL_RATE_MAIN 100    /* EKF, position control, navigation */
#define CONTROL_RATE_COMMS 10    /* MAVLink telemetry transmission */
#define CONTROL_RATE_SLOW 1      /* System health checks, data logging */

/* ===== IMU Configuration ===== */
#define IMU_COUNT 3
#define IMU_SAMPLE_RATE 1000     /* Hz */
#define IMU_GYRO_RANGE 2000      /* deg/s, options: 250, 500, 1000, 2000 */
#define IMU_ACCEL_RANGE 16       /* g, options: 2, 4, 8, 16 */
#define IMU_DLPF_BW 200          /* Hz, low-pass filter bandwidth */

/* ===== IMU Sensor Voting ===== */
#define IMU_AGREEMENT_THRESHOLD 0.1f   /* rad/s for gyro, m/s2 for accel */
#define IMU_REQUIRE_CONSENSUS 2        /* Require 2/3 agreement */

/* ===== Compass Configuration ===== */
#define COMPASS_COUNT 2
#define COMPASS_MAX_HEADING_DISAGREEMENT 45.0f  /* degrees */

/* ===== Barometer Configuration ===== */
#define BAROMETER_COUNT 2
#define BAROMETER_MAX_ALTITUDE_DISAGREEMENT 10.0f  /* meters */

/* ===== GNSS Configuration ===== */
#define GNSS_PRIMARY_I2C_ADDR 0x42
#define GNSS_SECONDARY_I2C_ADDR 0x43
#define GNSS_UPDATE_RATE 10      /* Hz */
#define GNSS_MIN_SATELLITES 5

/* ===== Extended Kalman Filter Configuration ===== */
#define EKF_UPDATE_RATE 200      /* Hz */
#define EKF_PREDICT_RATE 1000    /* Hz (high frequency prediction) */

/* Position and velocity noise */
#define EKF_PROCESS_NOISE_POS 0.01f
#define EKF_PROCESS_NOISE_VEL 0.1f
#define EKF_PROCESS_NOISE_ATT 0.001f

/* Measurement noise */
#define EKF_MEAS_NOISE_ACCEL 0.05f
#define EKF_MEAS_NOISE_GYRO 0.01f
#define EKF_MEAS_NOISE_COMPASS 5.0f    /* degrees */
#define EKF_MEAS_NOISE_BAROMETER 2.0f  /* meters */
#define EKF_MEAS_NOISE_GNSS_POS 5.0f   /* meters */
#define EKF_MEAS_NOISE_GNSS_VEL 0.5f   /* m/s */

/* ===== Attitude Control Configuration ===== */

/* PID gains for angle control (outer loop) */
#define ATTITUDE_CONTROL_ANGLE_P 4.5f
#define ATTITUDE_CONTROL_ANGLE_I 0.05f
#define ATTITUDE_CONTROL_ANGLE_D 0.3f
#define ATTITUDE_CONTROL_ANGLE_IMAX 1.0f

/* PID gains for rate control (inner loop) */
#define ATTITUDE_CONTROL_RATE_P 0.15f
#define ATTITUDE_CONTROL_RATE_I 0.05f
#define ATTITUDE_CONTROL_RATE_D 0.006f
#define ATTITUDE_CONTROL_RATE_IMAX 0.3f

/* Angle limits */
#define ROLL_PITCH_MAX 45.0f     /* degrees */
#define YAW_RATE_MAX 180.0f      /* degrees/s */

/* ===== Position Control Configuration ===== */

/* PID gains for position control */
#define POSITION_CONTROL_P 2.0f
#define POSITION_CONTROL_I 0.05f
#define POSITION_CONTROL_D 0.0f
#define POSITION_CONTROL_IMAX 10.0f

/* Velocity limits */
#define VELOCITY_MAX 20.0f       /* m/s */
#define VERTICAL_VELOCITY_MAX 5.0f  /* m/s */

/* ===== Autopilot Configuration ===== */
#define WPNAV_ACCEPTANCE_RADIUS 20.0f  /* meters */
#define WPNAV_SPEED_TARGET 15.0f       /* m/s */
#define WPNAV_LOITER_RADIUS 50.0f      /* meters */

/* ===== Motor/Propeller Configuration ===== */
#define MOTOR_COUNT 4
#define MOTOR_PWM_MIN 1000       /* microseconds */
#define MOTOR_PWM_MAX 2000       /* microseconds */
#define MOTOR_UPDATE_RATE 400    /* Hz */

/* Motor mixer type */
#define MOTOR_MIXER_TYPE QUAD_X  /* QUAD_X, QUAD_PLUS, HEXA, OCTO */

/* ===== Failsafe Configuration ===== */

/* GPS Loss failsafe */
#define GPS_LOSS_TIMEOUT 3.0f    /* seconds until RTH triggered */

/* Attitude failsafe */
#define MAX_ROLL 80.0f           /* degrees */
#define MAX_PITCH 60.0f          /* degrees */

/* IMU failure detection */
#define IMU_FAILURE_MOTION_TIMEOUT 2.0f  /* seconds of stasis */
#define IMU_FAILURE_THRESHOLD 0.01f      /* rad/s */

/* Battery failsafe */
#define BATTERY_FAILSAFE_VOLTAGE 10.5f   /* Volts (3S LiPo) */
#define BATTERY_CAPACITY 5000.0f         /* mAh */

/* ===== Geofence Configuration ===== */
#define GEOFENCE_ENABLED 1
#define GEOFENCE_ALT_MAX 200.0f  /* meters above launch */
#define GEOFENCE_RADIUS 1000.0f  /* meters from launch point */

/* Geofence action on breach */
#define GEOFENCE_ACTION_LOITER 0
#define GEOFENCE_ACTION_RTH 1
#define GEOFENCE_ACTION_LAND 2
#define GEOFENCE_ACTION GEOFENCE_ACTION_RTH

/* ===== Communications Configuration ===== */
#define MAVLINK_BAUD_RATE 57600
#define MAVLINK_STREAM_RATE_ATTITUDE 50  /* Hz */
#define MAVLINK_STREAM_RATE_POSITION 20  /* Hz */
#define MAVLINK_STREAM_RATE_EXTRA1 10    /* Hz */

/* ===== Sensor Ranges ===== */
#define ALTITUDE_MAX 5000.0f     /* meters */
#define TEMPERATURE_MIN -40.0f   /* °C */
#define TEMPERATURE_MAX 85.0f    /* °C */

/* ===== Safety Margins ===== */
#define AIRSPEED_MIN 10.0f       /* m/s */
#define AIRSPEED_MAX 30.0f       /* m/s */

/* ===== Memory Configuration ===== */
#define MISSION_MAX_WAYPOINTS 100
#define LOG_BUFFER_SIZE 65536    /* bytes */
#define PARAMETER_STORAGE_SIZE 4096  /* bytes */

/* ===== Time Configuration ===== */
#define SYSTEM_TICK_RATE 1000    /* Hz */
#define TASK_WATCHDOG_TIMEOUT 1000  /* milliseconds */

#endif /* CONFIG_H */
