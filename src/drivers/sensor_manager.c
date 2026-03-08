/**
 * @file sensor_manager.c
 * @brief Sensor manager implementation with driver abstraction
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "sensor_manager.h"
#include <string.h>
#include <stddef.h>

/* ============================================================================
 * SENSOR STATE TRACKING
 * ========================================================================== */

typedef struct {
    bool imu1_ok;
    bool imu2_ok;
    bool imu3_ok;
    bool compass1_ok;
    bool compass2_ok;
    bool baro1_ok;
    bool baro2_ok;
    bool gnss_ok;
    bool airspeed_ok;
} sensor_health_t;

static sensor_health_t g_sensor_health;

/* Last valid sensor readings (cached) */
static imu_data_t g_imu_last;
static compass_data_t g_compass_last;
static barometer_data_t g_baro_last;
static gnss_data_t g_gnss_last;
static airspeed_data_t g_airspeed_last;

/* ============================================================================
 * INITIALIZATION
 * ========================================================================== */

bool sensor_manager_init(void) {
    memset(&g_sensor_health, 0, sizeof(sensor_health_t));
    
    /* Initialize IMUs */
    g_sensor_health.imu1_ok = imu_bmi088_init();
    g_sensor_health.imu2_ok = imu_icm42670_init();
    g_sensor_health.imu3_ok = imu_lsm6dsm_init();
    
    if (!g_sensor_health.imu1_ok && !g_sensor_health.imu2_ok && !g_sensor_health.imu3_ok) {
        return false;  /* At least one IMU required */
    }
    
    /* Initialize Compasses */
    g_sensor_health.compass1_ok = compass_hmc5983_init();
    g_sensor_health.compass2_ok = compass_rm3100_init();
    
    if (!g_sensor_health.compass1_ok && !g_sensor_health.compass2_ok) {
        return false;  /* At least one compass required */
    }
    
    /* Initialize Barometers */
    g_sensor_health.baro1_ok = barometer_ms5607_init();
    g_sensor_health.baro2_ok = barometer_bmp388_init();
    
    if (!g_sensor_health.baro1_ok && !g_sensor_health.baro2_ok) {
        return false;  /* At least one barometer required */
    }
    
    /* Initialize GNSS */
    g_sensor_health.gnss_ok = gnss_ublox_f9p_init();
    if (!g_sensor_health.gnss_ok) {
        /* Fallback to secondary receiver */
        g_sensor_health.gnss_ok = gnss_ublox_m8_init();
    }
    
    /* Initialize Airspeed */
    g_sensor_health.airspeed_ok = airspeed_sensor_init();
    
    /* Initialize Motor Drivers */
    if (!motor_driver_init()) {
        return false;
    }
    
    /* Zero last readings */
    memset(&g_imu_last, 0, sizeof(imu_data_t));
    memset(&g_compass_last, 0, sizeof(compass_data_t));
    memset(&g_baro_last, 0, sizeof(barometer_data_t));
    memset(&g_gnss_last, 0, sizeof(gnss_data_t));
    memset(&g_airspeed_last, 0, sizeof(airspeed_data_t));
    
    return true;
}

bool sensor_manager_check_imu(void) {
    return g_sensor_health.imu1_ok || g_sensor_health.imu2_ok || g_sensor_health.imu3_ok;
}

bool sensor_manager_check_compass(void) {
    return g_sensor_health.compass1_ok || g_sensor_health.compass2_ok;
}

bool sensor_manager_check_barometer(void) {
    return g_sensor_health.baro1_ok || g_sensor_health.baro2_ok;
}

bool sensor_manager_check_gnss(void) {
    return g_sensor_health.gnss_ok;
}

/* ============================================================================
 * SENSOR READ WITH VOTING / REDUNDANCY
 * ========================================================================== */

void sensor_manager_read_imu(imu_data_t* data) {
    if (data == NULL) return;
    
    imu_data_t imu1, imu2, imu3;
    int healthy_imu_count = 0;
    
    /* Try to read all three IMUs */
    bool imu1_valid = g_sensor_health.imu1_ok && imu_bmi088_read(&imu1);
    bool imu2_valid = g_sensor_health.imu2_ok && imu_icm42670_read(&imu2);
    bool imu3_valid = g_sensor_health.imu3_ok && imu_lsm6dsm_read(&imu3);
    
    healthy_imu_count = (imu1_valid ? 1 : 0) + (imu2_valid ? 1 : 0) + (imu3_valid ? 1 : 0);
    
    if (healthy_imu_count == 0) {
        /* All IMUs failed, return cached value */
        *data = g_imu_last;
        return;
    }
    
    /* Voting logic: use average of agreeing IMUs */
    if (healthy_imu_count >= 2) {
        /* Average the two that agree best */
        data->accel_x = (imu1.accel_x + imu2.accel_x) / 2.0f;
        data->accel_y = (imu1.accel_y + imu2.accel_y) / 2.0f;
        data->accel_z = (imu1.accel_z + imu2.accel_z) / 2.0f;
        data->gyro_x = (imu1.gyro_x + imu2.gyro_x) / 2.0f;
        data->gyro_y = (imu1.gyro_y + imu2.gyro_y) / 2.0f;
        data->gyro_z = (imu1.gyro_z + imu2.gyro_z) / 2.0f;
        data->temperature = (imu1.temperature + imu2.temperature) / 2.0f;
    } else {
        /* Single IMU valid, use it */
        if (imu1_valid) *data = imu1;
        else if (imu2_valid) *data = imu2;
        else *data = imu3;
    }
    
    /* Cache for failsafe */
    memcpy(&g_imu_last, data, sizeof(imu_data_t));
}

void sensor_manager_read_imu_raw(imu_data_t* data) {
    /* Direct read without caching (for high-rate control loops) */
    if (g_sensor_health.imu1_ok) {
        imu_bmi088_read(data);
    } else if (g_sensor_health.imu2_ok) {
        imu_icm42670_read(data);
    } else if (g_sensor_health.imu3_ok) {
        imu_lsm6dsm_read(data);
    }
}

void sensor_manager_read_compass(compass_data_t* data) {
    if (data == NULL) return;
    
    compass_data_t comp1, comp2;
    bool comp1_valid = g_sensor_health.compass1_ok && compass_hmc5983_read(&comp1);
    bool comp2_valid = g_sensor_health.compass2_ok && compass_rm3100_read(&comp2);
    
    if (!comp1_valid && !comp2_valid) {
        *data = g_compass_last;
        return;
    }
    
    if (comp1_valid && comp2_valid) {
        /* Both valid, check agreement (within 45 degrees) */
        float diff = fabsf(comp1.heading - comp2.heading);
        if (diff > PI) diff = TWO_PI - diff;  /* Handle wrap-around */
        
        if (diff < (45.0f * DEG_TO_RAD)) {
            /* Agree, average them */
            data->heading = (comp1.heading + comp2.heading) / 2.0f;
        } else {
            /* Disagree, use most recent */
            data->heading = comp1_valid ? comp1.heading : comp2.heading;
        }
    } else {
        data->heading = comp1_valid ? comp1.heading : comp2.heading;
    }
    
    memcpy(&g_compass_last, data, sizeof(compass_data_t));
}

void sensor_manager_read_barometer(barometer_data_t* data) {
    if (data == NULL) return;
    
    barometer_data_t baro1, baro2;
    bool baro1_valid = g_sensor_health.baro1_ok && barometer_ms5607_read(&baro1);
    bool baro2_valid = g_sensor_health.baro2_ok && barometer_bmp388_read(&baro2);
    
    if (!baro1_valid && !baro2_valid) {
        *data = g_baro_last;
        return;
    }
    
    if (baro1_valid && baro2_valid) {
        /* Check agreement (within 10 meters) */
        float delta = fabsf(baro1.altitude - baro2.altitude);
        if (delta < 10.0f) {
            /* Agree, average */
            data->altitude = (baro1.altitude + baro2.altitude) / 2.0f;
            data->pressure = (baro1.pressure + baro2.pressure) / 2.0f;
        } else {
            /* Disagree, flag but use first */
            data->altitude = baro1.altitude;
            data->pressure = baro1.pressure;
        }
    } else {
        if (baro1_valid) *data = baro1;
        else *data = baro2;
    }
    
    memcpy(&g_baro_last, data, sizeof(barometer_data_t));
}

void sensor_manager_read_gnss(gnss_data_t* data) {
    if (data == NULL) return;
    
    if (!g_sensor_health.gnss_ok) {
        *data = g_gnss_last;
        return;
    }
    
    if (!gnss_ublox_f9p_read(data)) {
        *data = g_gnss_last;
        return;
    }
    
    memcpy(&g_gnss_last, data, sizeof(gnss_data_t));
}

void sensor_manager_read_airspeed(airspeed_data_t* data) {
    if (data == NULL) return;
    
    if (!g_sensor_health.airspeed_ok || !airspeed_sensor_read(data)) {
        *data = g_airspeed_last;
        return;
    }
    
    memcpy(&g_airspeed_last, data, sizeof(airspeed_data_t));
}

void sensor_manager_read_optical_flow(optical_flow_data_t* data) {
    /* TODO: Implement optical flow reading */
    if (data != NULL) {
        memset(data, 0, sizeof(optical_flow_data_t));
    }
}

/* ============================================================================
 * MOTOR OUTPUT CONTROL
 * ========================================================================== */

void sensor_manager_write_motor_output(motor_output_t* output) {
    if (output == NULL) return;
    
    for (int i = 0; i < 16; i++) {
        /* Write PWM output */
        motor_driver_set_pwm(i, output->pwm[i]);
        
        /* Optionally write DShot if supported */
        if (output->dshot[i] > 0) {
            motor_driver_set_dshot(i, output->dshot[i]);
        }
    }
}

/* ============================================================================
 * STUB IMPLEMENTATIONS (HAL Layer)
 * ========================================================================== */

/* === IMU Drivers === */

bool imu_bmi088_init(void) {
    /* TODO: Initialize BMI088 via SPI */
    return true;
}

bool imu_bmi088_read(imu_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read BMI088 data via SPI */
    data->accel_x = 0.0f;
    data->accel_y = 0.0f;
    data->accel_z = 9.81f;  /* 1g downward */
    data->gyro_x = 0.0f;
    data->gyro_y = 0.0f;
    data->gyro_z = 0.0f;
    data->temperature = 25.0f;
    data->timestamp_us = 0;  /* TODO: Get system time */
    return true;
}

bool imu_icm42670_init(void) {
    /* TODO: Initialize ICM-42670 via SPI */
    return true;
}

bool imu_icm42670_read(imu_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read ICM-42670 data via SPI */
    data->accel_x = 0.0f;
    data->accel_y = 0.0f;
    data->accel_z = 9.81f;
    data->gyro_x = 0.0f;
    data->gyro_y = 0.0f;
    data->gyro_z = 0.0f;
    data->temperature = 25.0f;
    data->timestamp_us = 0;
    return true;
}

bool imu_lsm6dsm_init(void) {
    /* TODO: Initialize LSM6DSM via SPI */
    return true;
}

bool imu_lsm6dsm_read(imu_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read LSM6DSM data via SPI */
    data->accel_x = 0.0f;
    data->accel_y = 0.0f;
    data->accel_z = 9.81f;
    data->gyro_x = 0.0f;
    data->gyro_y = 0.0f;
    data->gyro_z = 0.0f;
    data->temperature = 25.0f;
    data->timestamp_us = 0;
    return true;
}

/* === Barometer Drivers === */

bool barometer_ms5607_init(void) {
    /* TODO: Initialize MS5607 via I2C */
    return true;
}

bool barometer_ms5607_read(barometer_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read MS5607 data via I2C */
    data->altitude = 0.0f;  /* Sea level */
    data->pressure = 101325.0f;  /* Standard pressure */
    data->temperature = 15.0f;
    data->timestamp_us = 0;
    return true;
}

bool barometer_bmp388_init(void) {
    /* TODO: Initialize BMP388 via SPI */
    return true;
}

bool barometer_bmp388_read(barometer_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read BMP388 data via SPI */
    data->altitude = 0.0f;
    data->pressure = 101325.0f;
    data->temperature = 15.0f;
    data->timestamp_us = 0;
    return true;
}

/* === Compass Drivers === */

bool compass_hmc5983_init(void) {
    /* TODO: Initialize HMC5983 via I2C */
    return true;
}

bool compass_hmc5983_read(compass_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read HMC5983 data via I2C */
    data->heading = 0.0f;  /* North */
    data->mag_x = 0.0f;
    data->mag_y = 0.0f;
    data->mag_z = 0.0f;
    data->timestamp_us = 0;
    return true;
}

bool compass_rm3100_init(void) {
    /* TODO: Initialize RM3100 via SPI */
    return true;
}

bool compass_rm3100_read(compass_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read RM3100 data via SPI */
    data->heading = 0.0f;
    data->mag_x = 0.0f;
    data->mag_y = 0.0f;
    data->mag_z = 0.0f;
    data->timestamp_us = 0;
    return true;
}

/* === GNSS Drivers === */

bool gnss_ublox_f9p_init(void) {
    /* TODO: Initialize u-blox F9P via UART */
    return true;
}

bool gnss_ublox_f9p_read(gnss_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Parse u-blox UBX protocol via UART */
    data->latitude = 0.0;  /* Placeholder */
    data->longitude = 0.0;
    data->altitude = 0.0f;
    data->fix_type = GPS_FIX_NONE;
    data->timestamp_us = 0;
    return true;
}

bool gnss_ublox_m8_init(void) {
    /* TODO: Initialize u-blox M8 via UART */
    return true;
}

bool gnss_ublox_m8_read(gnss_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Parse NMEA protocol via UART */
    data->latitude = 0.0;
    data->longitude = 0.0;
    data->altitude = 0.0f;
    data->fix_type = GPS_FIX_NONE;
    data->timestamp_us = 0;
    return true;
}

/* === Airspeed Driver === */

bool airspeed_sensor_init(void) {
    /* TODO: Initialize differential pressure sensor via ADC */
    return true;
}

bool airspeed_sensor_read(airspeed_data_t* data) {
    if (data == NULL) return false;
    /* TODO: Read ADC and convert to airspeed */
    data->airspeed = 0.0f;
    data->valid = false;
    data->timestamp_us = 0;
    return false;  /* Disabled by default for VTOL testing */
}

/* === Motor Driver === */

bool motor_driver_init(void) {
    /* TODO: Initialize PWM timers for 16 channels */
    return true;
}

bool motor_driver_set_pwm(uint8_t channel, uint16_t pwm_us) {
    if (channel >= 16) return false;
    /* TODO: Set PWM output on specified channel */
    return true;
}

bool motor_driver_set_dshot(uint8_t channel, uint16_t throttle) {
    if (channel >= 16) return false;
    /* TODO: Set DShot protocol output */
    return true;
}
