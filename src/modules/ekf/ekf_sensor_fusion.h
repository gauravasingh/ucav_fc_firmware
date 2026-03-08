/**
 * @file ekf_sensor_fusion.h
 * @brief Extended Kalman Filter for sensor fusion
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef EKF_SENSOR_FUSION_H
#define EKF_SENSOR_FUSION_H

#include "../common_types.h"

/* ============================================================================
 * EKF CONFIGURATION
 * ========================================================================== */

#define EKF_STATE_SIZE      23  /* [px, py, pz, vx, vy, vz, q0-q3, bax, bay, baz, bgx, bgy, bgz, mz, ...] */
#define EKF_UPDATE_FREQ_HZ  200 /* 200 Hz update rate */

/* ============================================================================
 * INITIALIZATION & CONTROL
 * ========================================================================== */

/**
 * Initialize the EKF with default parameters
 */
bool ekf_init(parameters_t* params);

/**
 * Perform EKF predict step with IMU data
 * Should be called at high rate (1 kHz)
 */
void ekf_predict(imu_data_t* imu);

/**
 * Get current state estimate from EKF
 */
void ekf_get_state(state_vector_t* state);

/* ============================================================================
 * MEASUREMENT UPDATES
 * ========================================================================== */

/**
 * Update EKF with compass (magnetometer) measurement
 */
void ekf_update_compass(float heading_rad);

/**
 * Update EKF with barometer measurement
 */
void ekf_update_barometer(float altitude_m);

/**
 * Update EKF with GNSS measurement
 */
void ekf_update_gnss(gnss_data_t* gnss);

/**
 * Update EKF with airspeed measurement
 */
void ekf_update_airspeed(airspeed_data_t* airspeed);

/**
 * Update EKF with optical flow measurement
 */
void ekf_update_optical_flow(optical_flow_data_t* flow);

/* ============================================================================
 * DIAGNOSTICS
 * ========================================================================== */

/**
 * Get EKF covariance (uncertainty)
 */
void ekf_get_covariance(ekf_covariance_t* cov);

/**
 * Get EKF health status
 */
void ekf_get_health_flags(uint32_t* flags);

#endif /* EKF_SENSOR_FUSION_H */
