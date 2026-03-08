/**
 * @file common_types.h
 * @brief Common data types and structures for UCAV Flight Controller
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <math.h>

/* ============================================================================
 * MATHEMATICAL CONSTANTS
 * ========================================================================== */

#define PI                  3.14159265358979f
#define TWO_PI              6.28318530717959f
#define DEG_TO_RAD          (PI / 180.0f)
#define RAD_TO_DEG          (180.0f / PI)
#define G_ACCEL             9.80665f  /* Standard gravity */
#define EARTH_MEAN_RADIUS   6371000.0f /* meters */

/* ============================================================================
 * TIMING DEFINITIONS
 * ========================================================================== */

#define SYSTEM_TICK_FREQ_HZ 1000        /* System tick frequency in Hz */
#define IMU_UPDATE_FREQ_HZ  1000        /* IMU update frequency */
#define EKF_UPDATE_FREQ_HZ  200         /* EKF update frequency */
#define ATTITUDE_CTRL_HZ    400         /* Attitude control loop */
#define POSITION_CTRL_HZ    100         /* Position control loop */
#define NAV_UPDATE_HZ       10          /* Navigation update rate */

/* ============================================================================
 * VECTOR AND MATRIX TYPES
 * ========================================================================== */

typedef struct {
    float x;
    float y;
    float z;
} vector3_t;

typedef struct {
    float x;
    float y;
    float z;
    float w;
} quaternion_t;

typedef struct {
    float m[3][3];
} matrix3_t;

typedef struct {
    float m[4][4];
} matrix4_t;

/* ============================================================================
 * SENSOR DATA STRUCTURES
 * ========================================================================== */

typedef struct {
    float accel_x;          /* m/s^2 */
    float accel_y;
    float accel_z;
    float gyro_x;           /* rad/s */
    float gyro_y;
    float gyro_z;
    float temperature;      /* Celsius */
    uint64_t timestamp_us;  /* microseconds */
} imu_data_t;

typedef struct {
    float mag_x;            /* Gauss */
    float mag_y;
    float mag_z;
    float heading;          /* radians from North */
    uint64_t timestamp_us;
} compass_data_t;

typedef struct {
    float pressure;         /* Pa */
    float altitude;         /* meters (MSL barometric) */
    float temperature;      /* Celsius */
    uint64_t timestamp_us;
} barometer_data_t;

typedef struct {
    double latitude;        /* WGS84 degrees */
    double longitude;
    float altitude;         /* meters MSL */
    float velocity_n;       /* North velocity (m/s) */
    float velocity_e;       /* East velocity (m/s) */
    float velocity_d;       /* Down velocity (m/s) */
    uint8_t fix_type;       /* 0=none, 1=GPS, 2=DGPS, 3=RTK fixed, 4=RTK float */
    uint8_t num_satellites;
    float hdop;             /* Horizontal dilution of precision */
    float vdop;
    uint64_t timestamp_us;
} gnss_data_t;

typedef struct {
    float airspeed;         /* m/s */
    float differential_pressure; /* Pa */
    float temperature;      /* Celsius */
    bool valid;
    uint64_t timestamp_us;
} airspeed_data_t;

typedef struct {
    float vx;               /* pixels/sec */
    float vy;
    float distance;         /* optical flow distance (meters) */
    uint8_t quality;        /* 0-255, 255 = highest quality */
    uint64_t timestamp_us;
} optical_flow_data_t;

/* ============================================================================
 * STATE DATA STRUCTURES
 * ========================================================================== */

typedef struct {
    quaternion_t q;         /* Attitude quaternion */
    float roll;             /* radians */
    float pitch;
    float yaw;
    float roll_rate;        /* rad/s */
    float pitch_rate;
    float yaw_rate;
} attitude_state_t;

typedef struct {
    double latitude;        /* WGS84 */
    double longitude;
    float altitude;         /* MSL (meters) */
    float altitude_agl;     /* Above-ground-level (meters) */
} position_state_t;

typedef struct {
    float v_north;          /* m/s */
    float v_east;
    float v_down;
    float speed_ground;     /* sqrt(v_north^2 + v_east^2) */
    float speed_air;        /* from airspeed sensor */
} velocity_state_t;

typedef struct {
    attitude_state_t attitude;
    position_state_t position;
    velocity_state_t velocity;
    vector3_t accel_bias;   /* Accelerometer bias */
    vector3_t gyro_bias;    /* Gyroscope bias */
    uint64_t timestamp_us;
} state_vector_t;

/* ============================================================================
 * CONTROL OUTPUT STRUCTURES
 * ========================================================================== */

typedef struct {
    float roll_rate_cmd;    /* rad/s desired angular velocity */
    float pitch_rate_cmd;
    float yaw_rate_cmd;
    float throttle_cmd;     /* 0.0 to 1.0 */
} rate_control_output_t;

typedef struct {
    float roll_cmd;         /* radians */
    float pitch_cmd;
    float yaw_cmd;
} attitude_setpoint_t;

typedef struct {
    uint16_t pwm[16];       /* PWM values (1000-2000 µs) */
    uint16_t dshot[16];     /* DShot throttle (0-2048) */
} motor_output_t;

/* ============================================================================
 * FLIGHT MODES AND STATES
 * ========================================================================== */

typedef enum {
    FLIGHT_MODE_MANUAL = 0,
    FLIGHT_MODE_STABILIZE,
    FLIGHT_MODE_AUTO,
    FLIGHT_MODE_RTH,
    FLIGHT_MODE_LOITER,
    FLIGHT_MODE_LAND,
    FLIGHT_MODE_FAILSAFE,
    FLIGHT_MODE_ACRO
} flight_mode_enum_t;

typedef enum {
    ARM_STATE_DISARMED = 0,
    ARM_STATE_ARMED,
    ARM_STATE_EMERGENCY
} arm_state_enum_t;

typedef enum {
    GPS_FIX_NONE = 0,
    GPS_FIX_GPS,
    GPS_FIX_DGPS,
    GPS_FIX_RTK_FIXED,
    GPS_FIX_RTK_FLOAT
} gps_fix_enum_t;

typedef enum {
    FAILSAFE_NONE = 0,
    FAILSAFE_GPS_LOSS,
    FAILSAFE_COMMS_LOSS,
    FAILSAFE_LOW_BATTERY,
    FAILSAFE_IMU_FAILURE,
    FAILSAFE_SENSOR_FAILURE,
    FAILSAFE_ATTITUDE_UNRECOVERABLE,
    FAILSAFE_MANUAL_TRIGGER
} failsafe_reason_enum_t;

typedef struct {
    flight_mode_enum_t mode;
    arm_state_enum_t arm_state;
    failsafe_reason_enum_t failsafe_reason;
    bool gps_ok;
    bool imu_ok;
    bool compass_ok;
    bool baro_ok;
    uint32_t uptime_ms;
} system_state_t;

/* ============================================================================
 * COVARIANCE AND UNCERTAINTY
 * ========================================================================== */

typedef struct {
    float P[23][23];        /* State covariance matrix (23x23 for EKF state) */
    float Q[23];            /* Process noise diagonal */
    float R[6];             /* Measurement noise diagonal */
} ekf_covariance_t;

/* ============================================================================
 * MISSION AND NAVIGATION
 * ========================================================================== */

typedef struct {
    uint16_t sequence;
    double latitude;        /* WGS84 */
    double longitude;
    float altitude;         /* MSL (meters) */
    uint8_t command;        /* MAVLink command ID */
    uint8_t frame;          /* 0=absolute, 3=relative */
    float param1;           /* varies by command */
    float param2;
    float param3;
    float param4;
} waypoint_t;

typedef struct {
    waypoint_t waypoints[100];  /* Max 100 waypoints per mission */
    uint16_t num_waypoints;
    uint16_t current_waypoint;
    bool is_loaded;
} mission_t;

typedef struct {
    double home_lat;        /* Home location */
    double home_lon;
    float home_alt;
    bool home_set;
    double loiter_lat;      /* Loiter center */
    double loiter_lon;
    float loiter_radius;    /* meters */
    float loiter_alt;       /* altitude for loiter */
} navigation_state_t;

/* ============================================================================
 * PARAMETER STORAGE
 * ========================================================================== */

typedef struct {
    /* Control gains */
    float att_p_roll;
    float att_i_roll;
    float att_d_roll;
    float att_p_pitch;
    float att_i_pitch;
    float att_d_pitch;
    float att_p_yaw;
    float att_i_yaw;
    float att_d_yaw;
    
    /* Position control */
    float pos_p_xy;
    float pos_i_xy;
    float pos_d_xy;
    float pos_p_z;
    float pos_i_z;
    
    /* Navigation */
    float cruise_airspeed;  /* m/s */
    float cruise_throttle;  /* 0-1 */
    float max_bank_angle;   /* radians */
    float max_pitch_angle;
    
    /* Failsafe timeouts */
    uint32_t gps_timeout_ms;
    uint32_t comms_timeout_ms;
    uint32_t low_battery_voltage;
    
    /* Geofence */
    double geofence_lat;
    double geofence_lon;
    float geofence_radius;
    float geofence_alt_min;
    float geofence_alt_max;
    
} parameters_t;

#endif /* COMMON_TYPES_H */
