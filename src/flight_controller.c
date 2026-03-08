/**
 * @file flight_controller.c
 * @brief Main flight controller implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "flight_controller.h"
#include "drivers/sensor_manager.h"
#include "modules/ekf/ekf_sensor_fusion.h"
#include "modules/control/attitude_controller.h"
#include "modules/control/position_controller.h"
#include "modules/navigator/autopilot.h"
#include "modules/safety/failsafe_manager.h"
#include "modules/comms/mavlink_handler.h"
#include <string.h>

/* ============================================================================
 * GLOBAL STATE VARIABLES
 * ========================================================================== */

static state_vector_t g_state;
static system_state_t g_system_state;
static motor_output_t g_motor_output;
static attitude_setpoint_t g_attitude_sp;
static position_state_t g_position_sp;
static parameters_t g_params;
static uint32_t g_loop_counter = 0;

/* ============================================================================
 * INITIALIZATION
 * ========================================================================== */

bool flight_controller_init(void) {
    /* Initialize sensor drivers */
    if (!sensor_manager_init()) {
        return false;
    }
    
    /* Initialize EKF */
    if (!ekf_init(&g_params)) {
        return false;
    }
    
    /* Initialize attitude controller */
    if (!attitude_controller_init(&g_params)) {
        return false;
    }
    
    /* Initialize position controller */
    if (!position_controller_init(&g_params)) {
        return false;
    }
    
    /* Initialize navigator */
    if (!autopilot_init()) {
        return false;
    }
    
    /* Initialize failsafe manager */
    if (!failsafe_manager_init()) {
        return false;
    }
    
    /* Initialize communications */
    if (!mavlink_handler_init()) {
        return false;
    }
    
    /* Initialize system state */
    g_system_state.mode = FLIGHT_MODE_STABILIZE;
    g_system_state.arm_state = ARM_STATE_DISARMED;
    g_system_state.failsafe_reason = FAILSAFE_NONE;
    g_system_state.uptime_ms = 0;
    
    /* Zero control outputs */
    memset(&g_motor_output, 0, sizeof(motor_output_t));
    memset(&g_attitude_sp, 0, sizeof(attitude_setpoint_t));
    memset(&g_position_sp, 0, sizeof(position_state_t));
    
    return true;
}

bool flight_controller_preflight_check(void) {
    bool all_ok = true;
    
    /* Check each sensor */
    g_system_state.imu_ok = sensor_manager_check_imu();
    g_system_state.compass_ok = sensor_manager_check_compass();
    g_system_state.baro_ok = sensor_manager_check_barometer();
    g_system_state.gps_ok = sensor_manager_check_gnss();
    
    if (!g_system_state.imu_ok) {
        all_ok = false;
        mavlink_send_status_text("ERROR: IMU failed preflight check");
    }
    
    if (!g_system_state.gps_ok) {
        all_ok = false;
        mavlink_send_status_text("WARNING: GPS not ready, using INS");
    }
    
    if (!all_ok) {
        return false;
    }
    
    return true;
}

/* ============================================================================
 * MAIN CONTROL LOOPS
 * ========================================================================== */

void flight_controller_update(void) {
    g_loop_counter++;
    
    /* ====================================================================
     * STAGE 1: READ SENSORS
     * ==================================================================== */
    
    imu_data_t imu_data;
    compass_data_t compass_data;
    barometer_data_t baro_data;
    gnss_data_t gnss_data;
    airspeed_data_t airspeed_data;
    
    sensor_manager_read_imu(&imu_data);
    sensor_manager_read_compass(&compass_data);
    sensor_manager_read_barometer(&baro_data);
    sensor_manager_read_gnss(&gnss_data);
    sensor_manager_read_airspeed(&airspeed_data);
    
    /* ====================================================================
     * STAGE 2: SENSOR FUSION (EKF)
     * ==================================================================== */
    
    ekf_predict(&imu_data);
    
    /* Fuse compass measurement */
    if (g_system_state.compass_ok) {
        ekf_update_compass(compass_data.heading);
    }
    
    /* Fuse barometer measurement */
    if (g_system_state.baro_ok) {
        ekf_update_barometer(baro_data.altitude);
    }
    
    /* Fuse GPS measurement */
    if (g_system_state.gps_ok && gnss_data.fix_type >= GPS_FIX_GPS) {
        ekf_update_gnss(&gnss_data);
    }
    
    /* Get fused state */
    ekf_get_state(&g_state);
    
    /* Update barometric altitude for failsafe */
    g_state.position.altitude_agl = g_state.position.altitude - baro_data.altitude;
    
    /* ====================================================================
     * STAGE 3: FAILSAFE CHECK
     * ==================================================================== */
    
    failsafe_reason_enum_t failsafe = failsafe_manager_update(
        &g_state, 
        &gnss_data, 
        airspeed_data.valid
    );
    
    if (failsafe != FAILSAFE_NONE) {
        g_system_state.failsafe_reason = failsafe;
        g_system_state.mode = FLIGHT_MODE_FAILSAFE;
    }
    
    /* ====================================================================
     * STAGE 4: AUTOPILOT GUIDANCE (Navigation)
     * ==================================================================== */
    
    if (g_system_state.mode == FLIGHT_MODE_AUTO || 
        g_system_state.mode == FLIGHT_MODE_RTH ||
        g_system_state.mode == FLIGHT_MODE_LOITER) {
        
        /* Update autopilot */
        autopilot_update(&g_state);
        
        /* Get position setpoint from autopilot */
        autopilot_get_position_target(&g_position_sp);
    }
    
    /* ====================================================================
     * STAGE 5: POSITION CONTROLLER
     * ==================================================================== */
    
    if (g_system_state.mode != FLIGHT_MODE_MANUAL) {
        /* Position controller outputs attitude reference */
        position_controller_update(
            &g_state.position,
            &g_state.velocity,
            &g_position_sp,
            &g_attitude_sp
        );
    }
    
    /* ====================================================================
     * STAGE 6: TELEMETRY & LOGGING
     * ==================================================================== */
    
    mavlink_send_heartbeat(&g_system_state);
    mavlink_send_attitude(&g_state.attitude);
    mavlink_send_position(&g_state.position);
    mavlink_send_gps(&gnss_data);
    
    data_logger_log_imu(&imu_data);
    data_logger_log_state(&g_state);
    
    /* ====================================================================
     * STAGE 7: SYSTEM STATUS UPDATE
     * ==================================================================== */
    
    g_system_state.uptime_ms += 10;  /* 100 Hz loop = 10 ms per cycle */
}

void flight_controller_fast_update(void) {
    /* Read raw IMU (at 1 kHz internally) */
    imu_data_t imu_raw;
    sensor_manager_read_imu_raw(&imu_raw);
    
    /* ====================================================================
     * ATTITUDE CONTROL LOOP (400 Hz)
     * ==================================================================== */
    
    if (g_system_state.arm_state == ARM_STATE_ARMED) {
        
        rate_control_output_t rate_output;
        
        switch (g_system_state.mode) {
            case FLIGHT_MODE_MANUAL:
                /* Pass-through from RC */
                rate_output.roll_rate_cmd = g_attitude_sp.roll_rate;
                rate_output.pitch_rate_cmd = g_attitude_sp.pitch_rate;
                rate_output.yaw_rate_cmd = g_attitude_sp.yaw_rate;
                rate_output.throttle_cmd = g_attitude_sp.throttle;
                break;
                
            case FLIGHT_MODE_STABILIZE:
            case FLIGHT_MODE_AUTO:
            case FLIGHT_MODE_LOITER:
            case FLIGHT_MODE_RTH:
                /* Attitude controller */
                attitude_controller_update(
                    &g_state.attitude,
                    &g_attitude_sp,
                    &rate_output
                );
                break;
                
            case FLIGHT_MODE_ACRO:
                /* Direct rate control */
                rate_output = *(rate_control_output_t*)&g_attitude_sp;
                break;
                
            case FLIGHT_MODE_FAILSAFE:
            case FLIGHT_MODE_LAND:
            default:
                /* Safe: neutral throttle, level attitude */
                rate_output.roll_rate_cmd = 0.0f;
                rate_output.pitch_rate_cmd = 0.0f;
                rate_output.yaw_rate_cmd = 0.0f;
                rate_output.throttle_cmd = 0.0f;
                break;
        }
        
        /* Motor mixer: convert attitude commands to motor outputs */
        motor_mixer_update(&rate_output, &g_motor_output);
        
    } else {
        /* Disarmed: all motors off */
        for (int i = 0; i < 16; i++) {
            g_motor_output.pwm[i] = 1000;  /* Minimum throttle */
        }
    }
    
    /* Write motor commands */
    sensor_manager_write_motor_output(&g_motor_output);
}

/* ============================================================================
 * STATE GETTERS
 * ========================================================================== */

state_vector_t* flight_controller_get_state(void) {
    return &g_state;
}

system_state_t* flight_controller_get_system_status(void) {
    return &g_system_state;
}

motor_output_t* flight_controller_get_motor_output(void) {
    return &g_motor_output;
}

/* ============================================================================
 * COMMAND INTERFACE
 * ========================================================================== */

void flight_controller_set_mode(flight_mode_enum_t mode) {
    g_system_state.mode = mode;
    mavlink_send_status_text("Mode changed");
}

void flight_controller_set_armed(bool armed) {
    if (armed && !flight_controller_preflight_check()) {
        mavlink_send_status_text("ERROR: Preflight check failed");
        return;
    }
    
    g_system_state.arm_state = armed ? ARM_STATE_ARMED : ARM_STATE_DISARMED;
    mavlink_send_status_text(armed ? "ARMED" : "DISARMED");
}

void flight_controller_set_attitude_target(attitude_setpoint_t* target) {
    if (target != NULL) {
        memcpy(&g_attitude_sp, target, sizeof(attitude_setpoint_t));
    }
}

void flight_controller_set_position_target(position_state_t* target) {
    if (target != NULL) {
        memcpy(&g_position_sp, target, sizeof(position_state_t));
    }
}

void flight_controller_set_throttle(float throttle) {
    g_attitude_sp.throttle = (throttle < 0.0f) ? 0.0f : 
                             (throttle > 1.0f) ? 1.0f : throttle;
}
