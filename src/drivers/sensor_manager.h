/**
 * @file sensor_manager.h
 * @brief Hardware abstraction for sensor drivers
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include "../common_types.h"

/* ============================================================================
 * INITIALIZATION
 * ========================================================================== */

bool sensor_manager_init(void);
bool sensor_manager_check_imu(void);
bool sensor_manager_check_compass(void);
bool sensor_manager_check_barometer(void);
bool sensor_manager_check_gnss(void);

/* ============================================================================
 * SENSOR READ FUNCTIONS (blocking)
 * ========================================================================== */

void sensor_manager_read_imu(imu_data_t* data);
void sensor_manager_read_imu_raw(imu_data_t* data);
void sensor_manager_read_compass(compass_data_t* data);
void sensor_manager_read_barometer(barometer_data_t* data);
void sensor_manager_read_gnss(gnss_data_t* data);
void sensor_manager_read_airspeed(airspeed_data_t* data);
void sensor_manager_read_optical_flow(optical_flow_data_t* data);

/* ============================================================================
 * SENSOR WRITE FUNCTIONS
 * ========================================================================== */

void sensor_manager_write_motor_output(motor_output_t* output);

/* ============================================================================
 * INDIVIDUAL DRIVER FUNCTIONS
 * ========================================================================== */

/* -------- SPI Drivers (IMU, Barometer) -------- */

bool imu_bmi088_init(void);
bool imu_bmi088_read(imu_data_t* data);

bool imu_icm42670_init(void);
bool imu_icm42670_read(imu_data_t* data);

bool imu_lsm6dsm_init(void);
bool imu_lsm6dsm_read(imu_data_t* data);

bool barometer_ms5607_init(void);
bool barometer_ms5607_read(barometer_data_t* data);

bool barometer_bmp388_init(void);
bool barometer_bmp388_read(barometer_data_t* data);

/* -------- I2C Drivers (Compass) -------- */

bool compass_hmc5983_init(void);
bool compass_hmc5983_read(compass_data_t* data);

bool compass_rm3100_init(void);
bool compass_rm3100_read(compass_data_t* data);

/* -------- UART Drivers (GPS, Telemetry) -------- */

bool gnss_ublox_f9p_init(void);
bool gnss_ublox_f9p_read(gnss_data_t* data);

bool gnss_ublox_m8_init(void);
bool gnss_ublox_m8_read(gnss_data_t* data);

/* -------- ADC Drivers (Airspeed) -------- */

bool airspeed_sensor_init(void);
bool airspeed_sensor_read(airspeed_data_t* data);

/* -------- Motor Output (PWM/CAN) -------- */

bool motor_driver_init(void);
bool motor_driver_set_pwm(uint8_t channel, uint16_t pwm_us);
bool motor_driver_set_dshot(uint8_t channel, uint16_t throttle);

#endif /* SENSOR_MANAGER_H */
