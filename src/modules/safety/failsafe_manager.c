/**
 * @file failsafe_manager.c
 * @brief Failsafe implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "failsafe_manager.h"
#include <string.h>

typedef struct {
    uint32_t gps_loss_timer;
    uint32_t comms_loss_timer;
    uint32_t imu_failure_timer;
    uint32_t battery_low_timer;
    
    bool gps_previously_ok;
    uint32_t gps_timeout_ms;
    uint32_t comms_timeout_ms;
    
} failsafe_state_t;

static failsafe_state_t g_failsafe;

bool failsafe_manager_init(void) {
    memset(&g_failsafe, 0, sizeof(failsafe_state_t));
    g_failsafe.gps_timeout_ms = 3000;      /* 3 seconds */
    g_failsafe.comms_timeout_ms = 10000;   /* 10 seconds */
    g_failsafe.gps_previously_ok = false;
    return true;
}

failsafe_reason_enum_t failsafe_manager_update(
    state_vector_t* state,
    gnss_data_t* gnss,
    bool airspeed_ok) {
    
    if (state == NULL || gnss == NULL) {
        return FAILSAFE_NONE;
    }
    
    /* ====================================================================
     * GPS LOSS DETECTION
     * ==================================================================== */
    
    bool gps_ok = (gnss->fix_type >= GPS_FIX_GPS);
    
    if (!gps_ok && g_failsafe.gps_previously_ok) {
        g_failsafe.gps_loss_timer += 10;  /* 100 Hz update = 10 ms per call */
        
        if (g_failsafe.gps_loss_timer > g_failsafe.gps_timeout_ms) {
            return FAILSAFE_GPS_LOSS;
        }
    } else if (gps_ok) {
        g_failsafe.gps_loss_timer = 0;
        g_failsafe.gps_previously_ok = true;
    }
    
    /* ====================================================================
     * COMMUNICATION LOSS DETECTION
     * ==================================================================== */
    
    g_failsafe.comms_loss_timer += 10;  /* Assume no heartbeat update means loss */
    
    /* TODO: Reset timer when heartbeat received */
    
    if (g_failsafe.comms_loss_timer > g_failsafe.comms_timeout_ms) {
        return FAILSAFE_COMMS_LOSS;
    }
    
    /* ====================================================================
     * ATTITUDE UNRECOVERABLE
     * ==================================================================== */
    
    if (state->attitude.roll > (80.0f * DEG_TO_RAD) ||
        state->attitude.pitch > (60.0f * DEG_TO_RAD)) {
        return FAILSAFE_ATTITUDE_UNRECOVERABLE;
    }
    
    /* ====================================================================
     * IMU FAILURE (no acceleration measured for extended period)
     * ==================================================================== */
    
    if (fabs(state->attitude.roll_rate) < 0.01f &&
        fabs(state->attitude.pitch_rate) < 0.01f &&
        fabs(state->attitude.yaw_rate) < 0.01f) {
        g_failsafe.imu_failure_timer += 10;
        if (g_failsafe.imu_failure_timer > 2000) {  /* 2 seconds */
            return FAILSAFE_IMU_FAILURE;
        }
    } else {
        g_failsafe.imu_failure_timer = 0;
    }
    
    return FAILSAFE_NONE;
}
