/**
 * @file ekf_sensor_fusion.c
 * @brief Extended Kalman Filter implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "ekf_sensor_fusion.h"
#include <string.h>
#include <math.h>

/* ============================================================================
 * GLOBAL EKF STATE
 * ========================================================================== */

typedef struct {
    float x[EKF_STATE_SIZE];        /* State vector */
    float P[EKF_STATE_SIZE][EKF_STATE_SIZE]; /* Covariance matrix */
    
    /* Process noise */
    float q_accel;                  /* Accelerometer process noise */
    float q_gyro;                   /* Gyro process noise */
    float q_accel_bias;             /* Accel bias process noise */
    float q_gyro_bias;              /* Gyro bias process noise */
    
    /* Measurement noise */
    float r_compass;                /* Compass measurement noise */
    float r_baro;                   /* Barometer measurement noise */
    float r_gps_pos;                /* GPS position measurement noise */
    float r_gps_vel;                /* GPS velocity measurement noise */
    
    /* State indices */
    /* 0-2: position (lat/lon/alt) */
    /* 3-5: velocity (NED) */
    /* 6-9: attitude quaternion q0,q1,q2,q3 */
    /* 10-12: accel bias */
    /* 13-15: gyro bias */
    /* 16-22: reserved for future use */
    
    uint32_t update_count;
    uint64_t last_update_us;
    bool is_initialized;
} ekf_state_t;

static ekf_state_t g_ekf;

/* ============================================================================
 * MATRIX UTILITIES
 * ========================================================================== */

static inline void matrix_set_identity(float* M, int n) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            M[i * n + j] = (i == j) ? 1.0f : 0.0f;
        }
    }
}

static inline void matrix_mult(float* A, float* B, float* C, int m, int n, int p) {
    /* C = A * B (m x n) * (n x p) = (m x p) */
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < p; j++) {
            C[i * p + j] = 0.0f;
            for (int k = 0; k < n; k++) {
                C[i * p + j] += A[i * n + k] * B[k * p + j];
            }
        }
    }
}

static inline void matrix_transpose(float* A, float* AT, int m, int n) {
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            AT[j * m + i] = A[i * n + j];
        }
    }
}

static inline void matrix_add(float* A, float* B, float* C, int rows, int cols) {
    for (int i = 0; i < rows * cols; i++) {
        C[i] = A[i] + B[i];
    }
}

/* ============================================================================
 * QUATERNION UTILITIES
 * ========================================================================== */

static void quat_normalize(quaternion_t* q) {
    float norm = sqrtf(q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z);
    if (norm > 0.001f) {
        q->w /= norm;
        q->x /= norm;
        q->y /= norm;
        q->z /= norm;
    }
}

static quaternion_t quat_from_axis_angle(vector3_t* axis, float angle) {
    quaternion_t q;
    float half_angle = angle * 0.5f;
    float sin_half = sinf(half_angle);
    
    q.w = cosf(half_angle);
    q.x = axis->x * sin_half;
    q.y = axis->y * sin_half;
    q.z = axis->z * sin_half;
    
    quat_normalize(&q);
    return q;
}

static void quat_to_euler(quaternion_t* q, float* roll, float* pitch, float* yaw) {
    /* Extract Euler angles from quaternion */
    float q0 = q->w, q1 = q->x, q2 = q->y, q3 = q->z;
    
    *roll = atanf(2.0f * (q0 * q1 + q2 * q3) / (1.0f - 2.0f * (q1 * q1 + q2 * q2)));
    *pitch = asinf(2.0f * (q0 * q2 - q3 * q1));
    *yaw = atanf(2.0f * (q0 * q3 + q1 * q2) / (1.0f - 2.0f * (q2 * q2 + q3 * q3)));
}

/* ============================================================================
 * EKF INITIALIZATION
 * ========================================================================== */

bool ekf_init(parameters_t* params) {
    memset(&g_ekf, 0, sizeof(ekf_state_t));
    
    /* Initialize state vector to zero (neutral condition) */
    memset(g_ekf.x, 0, sizeof(g_ekf.x));
    
    /* Initialize quaternion to identity: q = [1, 0, 0, 0] */
    g_ekf.x[6] = 1.0f;  /* q0 (w component) */
    g_ekf.x[7] = 0.0f;  /* q1 (x component) */
    g_ekf.x[8] = 0.0f;  /* q2 (y component) */
    g_ekf.x[9] = 0.0f;  /* q3 (z component) */
    
    /* Initialize covariance matrix (large uncertainty initially) */
    matrix_set_identity((float*)g_ekf.P, EKF_STATE_SIZE);
    for (int i = 0; i < EKF_STATE_SIZE; i++) {
        g_ekf.P[i][i] *= 10.0f;  /* Large initial uncertainty */
    }
    
    /* Set process noise values */
    g_ekf.q_accel = 0.1f;      /* m^2/s^4 */
    g_ekf.q_gyro = 0.01f;      /* rad^2/s^2 */
    g_ekf.q_accel_bias = 0.001f;
    g_ekf.q_gyro_bias = 0.0001f;
    
    /* Set measurement noise values */
    g_ekf.r_compass = 0.1f;    /* rad */
    g_ekf.r_baro = 2.0f;       /* m */
    g_ekf.r_gps_pos = 2.0f;    /* m */
    g_ekf.r_gps_vel = 0.1f;    /* m/s */
    
    g_ekf.is_initialized = true;
    g_ekf.update_count = 0;
    g_ekf.last_update_us = 0;
    
    return true;
}

/* ============================================================================
 * PREDICT STEP
 * ========================================================================== */

void ekf_predict(imu_data_t* imu) {
    if (!g_ekf.is_initialized || imu == NULL) {
        return;
    }
    
    /* Time step */
    float dt = 0.001f;  /* Assuming 1 kHz IMU rate */
    
    /* Extract accelerations (compensate for bias) */
    float ax = imu->accel_x - g_ekf.x[10];  /* Subtract accel bias */
    float ay = imu->accel_y - g_ekf.x[11];
    float az = imu->accel_z - g_ekf.x[12];
    
    /* Extract angular rates (compensate for bias) */
    float gx = imu->gyro_x - g_ekf.x[13];  /* Subtract gyro bias */
    float gy = imu->gyro_y - g_ekf.x[14];
    float gz = imu->gyro_z - g_ekf.x[15];
    
    /* Update position from velocity */
    g_ekf.x[0] += g_ekf.x[3] * dt;  /* p += v * dt */
    g_ekf.x[1] += g_ekf.x[4] * dt;
    g_ekf.x[2] += g_ekf.x[5] * dt;
    
    /* Update velocity from acceleration */
    g_ekf.x[3] += ax * dt;           /* v += a * dt */
    g_ekf.x[4] += ay * dt;
    g_ekf.x[5] += az * dt;
    
    /* Update attitude (quaternion) from angular rate */
    /* q_new = q_old + 0.5 * [0, wx, wy, wz] * q_old * dt */
    float dq[4];
    dq[0] = -0.5f * (gx * g_ekf.x[7] + gy * g_ekf.x[8] + gz * g_ekf.x[9]) * dt;
    dq[1] =  0.5f * (gx * g_ekf.x[6] + gy * g_ekf.x[9] - gz * g_ekf.x[8]) * dt;
    dq[2] =  0.5f * (-gx * g_ekf.x[9] + gy * g_ekf.x[6] + gz * g_ekf.x[7]) * dt;
    dq[3] =  0.5f * (gx * g_ekf.x[8] - gy * g_ekf.x[7] + gz * g_ekf.x[6]) * dt;
    
    g_ekf.x[6] += dq[0];
    g_ekf.x[7] += dq[1];
    g_ekf.x[8] += dq[2];
    g_ekf.x[9] += dq[3];
    
    /* Normalize quaternion after update */
    quaternion_t q = { g_ekf.x[6], g_ekf.x[7], g_ekf.x[8], g_ekf.x[9] };
    quat_normalize(&q);
    g_ekf.x[6] = q.w;
    g_ekf.x[7] = q.x;
    g_ekf.x[8] = q.y;
    g_ekf.x[9] = q.z;
    
    /* Biases remain constant during predict */
    /* (No process noise applied in this simplified version) */
    
    /* In a full implementation, covariance would be updated here:
     * P = A*P*A^T + Q, where A is the Jacobian and Q is process noise
     */
}

/* ============================================================================
 * MEASUREMENT UPDATES
 * ========================================================================== */

void ekf_update_compass(float heading_rad) {
    if (!g_ekf.is_initialized) return;
    
    /* Compass provides heading measurement */
    /* Innovation (residual) = measurement - prediction */
    
    /* Get predicted heading from quaternion */
    float q0 = g_ekf.x[6], q1 = g_ekf.x[7], q2 = g_ekf.x[8], q3 = g_ekf.x[9];
    
    float predicted_heading = atan2f(
        2.0f * (q0 * q3 + q1 * q2),
        1.0f - 2.0f * (q2 * q2 + q3 * q3)
    );
    
    float innovation = heading_rad - predicted_heading;
    
    /* Wrap innovation to [-pi, pi] */
    while (innovation > PI) innovation -= TWO_PI;
    while (innovation < -PI) innovation += TWO_PI;
    
    /* Update: Apply small fraction of innovation to state */
    /* Kalman gain (simplified): high on yaw, low elsewhere */
    float K = 0.1f * 0.1f / (0.1f * 0.1f + g_ekf.r_compass);
    
    g_ekf.x[9] += K * innovation * 0.1f;  /* Update yaw via q3 */
    
    /* Normalize quaternion */
    quaternion_t q = { g_ekf.x[6], g_ekf.x[7], g_ekf.x[8], g_ekf.x[9] };
    quat_normalize(&q);
    g_ekf.x[6] = q.w;
    g_ekf.x[7] = q.x;
    g_ekf.x[8] = q.y;
    g_ekf.x[9] = q.z;
}

void ekf_update_barometer(float altitude_m) {
    if (!g_ekf.is_initialized) return;
    
    /* Innovation = measurement - prediction */
    float z_innovation = altitude_m - g_ekf.x[2];  /* altitude is state[2] */
    
    /* Simple proportional update */
    float K = 0.05f;
    g_ekf.x[2] += K * z_innovation;  /* Update altitude state */
    
    /* Also update vertical velocity */
    g_ekf.x[5] += K * z_innovation * 0.01f;
}

void ekf_update_gnss(gnss_data_t* gnss) {
    if (!g_ekf.is_initialized || gnss == NULL) return;
    
    if (gnss->fix_type < GPS_FIX_GPS) {
        return;  /* Invalid GPS fix */
    }
    
    /* Position update */
    float pos_innovation_lat = (float)(gnss->latitude - 0.0);  /* TODO: convert to NED */
    float pos_innovation_lon = (float)(gnss->longitude - 0.0);
    
    /* Velocity update */
    float vel_innovation_n = gnss->velocity_n - g_ekf.x[3];
    float vel_innovation_e = gnss->velocity_e - g_ekf.x[4];
    
    /* Kalman gains for GPS */
    float K_pos = 0.1f;
    float K_vel = 0.2f;
    
    /* Update position state (simplified - would use NED transform in real impl) */
    g_ekf.x[3] += K_vel * vel_innovation_n;
    g_ekf.x[4] += K_vel * vel_innovation_e;
    
    /* Update vertical velocity */
    float vel_innovation_d = gnss->velocity_d - g_ekf.x[5];
    g_ekf.x[5] += K_vel * vel_innovation_d;
}

void ekf_update_airspeed(airspeed_data_t* airspeed) {
    if (!g_ekf.is_initialized || airspeed == NULL || !airspeed->valid) {
        return;
    }
    
    /* Calculate expected airspeed from velocity state */
    /* Airspeed = sqrt(vx^2 + vy^2 + vz^2) */
    float expected_airspeed = sqrtf(
        g_ekf.x[3] * g_ekf.x[3] +
        g_ekf.x[4] * g_ekf.x[4] +
        g_ekf.x[5] * g_ekf.x[5]
    );
    
    float innovation = airspeed->airspeed - expected_airspeed;
    
    /* Update velocity slightly based on airspeed */
    float K = 0.05f;
    if (expected_airspeed > 1.0f) {
        float scale = (expected_airspeed + innovation) / expected_airspeed;
        g_ekf.x[3] *= scale;
        g_ekf.x[4] *= scale;
        g_ekf.x[5] *= scale;
    }
}

void ekf_update_optical_flow(optical_flow_data_t* flow) {
    if (!g_ekf.is_initialized || flow == NULL) {
        return;
    }
    
    /* Optical flow provides velocity in image plane */
    /* This would be fused for low-altitude or GPS-denied flight */
    /* TODO: Full optical flow integration */
}

/* ============================================================================
 * STATE GETTERS
 * ========================================================================== */

void ekf_get_state(state_vector_t* state) {
    if (state == NULL) return;
    
    /* Position */
    state->position.latitude = 0.0;      /* TODO: Convert from NED */
    state->position.longitude = 0.0;
    state->position.altitude = g_ekf.x[2];
    state->position.altitude_agl = g_ekf.x[2];
    
    /* Velocity */
    state->velocity.v_north = g_ekf.x[3];
    state->velocity.v_east = g_ekf.x[4];
    state->velocity.v_down = g_ekf.x[5];
    state->velocity.speed_ground = sqrtf(g_ekf.x[3] * g_ekf.x[3] + g_ekf.x[4] * g_ekf.x[4]);
    
    /* Attitude (quaternion and Euler) */
    state->attitude.q.w = g_ekf.x[6];
    state->attitude.q.x = g_ekf.x[7];
    state->attitude.q.y = g_ekf.x[8];
    state->attitude.q.z = g_ekf.x[9];
    
    quat_to_euler(&state->attitude.q, 
                  &state->attitude.roll, 
                  &state->attitude.pitch, 
                  &state->attitude.yaw);
    
    /* Biases */
    state->accel_bias.x = g_ekf.x[10];
    state->accel_bias.y = g_ekf.x[11];
    state->accel_bias.z = g_ekf.x[12];
    
    state->gyro_bias.x = g_ekf.x[13];
    state->gyro_bias.y = g_ekf.x[14];
    state->gyro_bias.z = g_ekf.x[15];
    
    state->timestamp_us = g_ekf.last_update_us;
}

void ekf_get_covariance(ekf_covariance_t* cov) {
    if (cov == NULL) return;
    
    memcpy(cov->P, (float*)g_ekf.P, sizeof(g_ekf.P));
}

void ekf_get_health_flags(uint32_t* flags) {
    if (flags == NULL) return;
    
    *flags = 0;
    if (g_ekf.is_initialized) {
        *flags |= 0x01;  /* EKF initialized */
    }
}
