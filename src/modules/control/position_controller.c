/**
 * @file position_controller.c
 * @brief Position control implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "position_controller.h"
#include <math.h>
#include <string.h>

typedef struct {
    float Kp_xy;
    float Ki_xy;
    float Kd_xy;
    float integral_x;
    float integral_y;
    float Kp_z;
    float Ki_z;
    float integral_z;
} position_controller_state_t;

static position_controller_state_t g_pos_ctrl;

bool position_controller_init(parameters_t* params) {
    if (params == NULL) return false;
    
    g_pos_ctrl.Kp_xy = params->pos_p_xy;
    g_pos_ctrl.Ki_xy = params->pos_i_xy;
    g_pos_ctrl.Kd_xy = params->pos_d_xy;
    g_pos_ctrl.Kp_z = params->pos_p_z;
    g_pos_ctrl.Ki_z = params->pos_i_z;
    
    g_pos_ctrl.integral_x = 0.0f;
    g_pos_ctrl.integral_y = 0.0f;
    g_pos_ctrl.integral_z = 0.0f;
    
    return true;
}

void position_controller_update(
    position_state_t* current_position,
    velocity_state_t* current_velocity,
    position_state_t* position_sp,
    attitude_setpoint_t* attitude_sp) {
    
    if (current_position == NULL || current_velocity == NULL ||
        position_sp == NULL || attitude_sp == NULL) {
        return;
    }
    
    float dt = 0.01f;  /* 100 Hz */
    
    /* Position error (simplified - would use geodetic distance in production) */
    float pos_error_x = 0.0f;  /* TODO: convert lat/lon to NED frame */
    float pos_error_y = 0.0f;
    float pos_error_z = position_sp->altitude - current_position->altitude;
    
    /* Proportional term */
    float vel_cmd_x = g_pos_ctrl.Kp_xy * pos_error_x;
    float vel_cmd_y = g_pos_ctrl.Kp_xy * pos_error_y;
    float vel_cmd_z = g_pos_ctrl.Kp_z * pos_error_z;
    
    /* Derivative term */
    float vel_error_x = vel_cmd_x - current_velocity->v_north;
    float vel_error_y = vel_cmd_y - current_velocity->v_east;
    float vel_error_z = vel_cmd_z - current_velocity->v_down;
    
    /* Compute attitude references from velocity errors */
    /* For hover/loiter: bank angle proportional to lateral velocity error */
    float max_pitch = 20.0f * DEG_TO_RAD;
    float max_roll = 20.0f * DEG_TO_RAD;
    
    attitude_sp->pitch = (vel_error_x / 10.0f) * max_pitch;
    attitude_sp->roll = (vel_error_y / 10.0f) * max_roll;
    
    /* Clamp attitudes */
    if (attitude_sp->pitch > max_pitch) attitude_sp->pitch = max_pitch;
    if (attitude_sp->pitch < -max_pitch) attitude_sp->pitch = -max_pitch;
    if (attitude_sp->roll > max_roll) attitude_sp->roll = max_roll;
    if (attitude_sp->roll < -max_roll) attitude_sp->roll = -max_roll;
    
    /* Altitude control via throttle */
    attitude_sp->throttle = 0.5f + g_pos_ctrl.Kp_z * pos_error_z * 0.01f;
    
    /* Clamp throttle */
    if (attitude_sp->throttle > 1.0f) attitude_sp->throttle = 1.0f;
    if (attitude_sp->throttle < 0.0f) attitude_sp->throttle = 0.0f;
    
    /* Yaw: maintain current yaw */
    attitude_sp->yaw = 0.0f;  /* TODO: allow yaw setpoint input */
}
