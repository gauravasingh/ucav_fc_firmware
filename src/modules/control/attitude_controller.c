/**
 * @file attitude_controller.c
 * @brief Attitude control implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "attitude_controller.h"
#include <string.h>
#include <math.h>

/* ============================================================================
 * PID CONTROLLER STATE
 * ========================================================================== */

typedef struct {
    float Kp;           /* Proportional gain */
    float Ki;           /* Integral gain */
    float Kd;           /* Derivative gain */
    float integral;     /* Accumulated integral term */
    float last_error;   /* For derivative calculation */
    float output_limit; /* Output saturation */
} pid_controller_t;

typedef struct {
    pid_controller_t roll_att;      /* Roll attitude controller */
    pid_controller_t pitch_att;     /* Pitch attitude controller */
    pid_controller_t yaw_att;       /* Yaw attitude controller */
    pid_controller_t roll_rate;     /* Roll rate controller */
    pid_controller_t pitch_rate;    /* Pitch rate controller */
    pid_controller_t yaw_rate;      /* Yaw rate controller */
} attitude_controller_state_t;

static attitude_controller_state_t g_att_ctrl;

/* ============================================================================
 * INITIALIZATION
 * ========================================================================== */

bool attitude_controller_init(parameters_t* params) {
    if (params == NULL) return false;
    
    /* Outer loop (attitude) */
    g_att_ctrl.roll_att.Kp = params->att_p_roll;
    g_att_ctrl.roll_att.Ki = params->att_i_roll;
    g_att_ctrl.roll_att.Kd = params->att_d_roll;
    g_att_ctrl.roll_att.output_limit = 2.0f;  /* rad/s */
    g_att_ctrl.roll_att.integral = 0.0f;
    
    g_att_ctrl.pitch_att.Kp = params->att_p_pitch;
    g_att_ctrl.pitch_att.Ki = params->att_i_pitch;
    g_att_ctrl.pitch_att.Kd = params->att_d_pitch;
    g_att_ctrl.pitch_att.output_limit = 2.0f;
    g_att_ctrl.pitch_att.integral = 0.0f;
    
    g_att_ctrl.yaw_att.Kp = params->att_p_yaw;
    g_att_ctrl.yaw_att.Ki = params->att_i_yaw;
    g_att_ctrl.yaw_att.Kd = params->att_d_yaw;
    g_att_ctrl.yaw_att.output_limit = 2.0f;
    g_att_ctrl.yaw_att.integral = 0.0f;
    
    /* Inner loop (rate) - typically higher gains */
    g_att_ctrl.roll_rate.Kp = 0.15f;
    g_att_ctrl.roll_rate.Ki = 0.05f;
    g_att_ctrl.roll_rate.Kd = 0.004f;
    g_att_ctrl.roll_rate.output_limit = 1.0f;
    
    g_att_ctrl.pitch_rate.Kp = 0.15f;
    g_att_ctrl.pitch_rate.Ki = 0.05f;
    g_att_ctrl.pitch_rate.Kd = 0.004f;
    g_att_ctrl.pitch_rate.output_limit = 1.0f;
    
    g_att_ctrl.yaw_rate.Kp = 0.10f;
    g_att_ctrl.yaw_rate.Ki = 0.02f;
    g_att_ctrl.yaw_rate.Kd = 0.002f;
    g_att_ctrl.yaw_rate.output_limit = 1.0f;
    
    return true;
}

/* ============================================================================
 * PID CONTROLLER
 * ========================================================================== */

static float pid_update(pid_controller_t* controller, float error, float dt) {
    if (dt <= 0.0f) dt = 0.0025f;  /* Default to 400 Hz */
    
    /* Proportional term */
    float P = controller->Kp * error;
    
    /* Integral term with anti-windup */
    controller->integral += error * dt;
    if (controller->integral > 1.0f) controller->integral = 1.0f;
    if (controller->integral < -1.0f) controller->integral = -1.0f;
    float I = controller->Ki * controller->integral;
    
    /* Derivative term */
    float D = controller->Kd * (error - controller->last_error) / dt;
    controller->last_error = error;
    
    /* Sum and saturate */
    float output = P + I + D;
    if (output > controller->output_limit) output = controller->output_limit;
    if (output < -controller->output_limit) output = -controller->output_limit;
    
    return output;
}

/* ============================================================================
 * ATTITUDE CONTROLLER UPDATE
 * ========================================================================== */

void attitude_controller_update(
    attitude_state_t* current_attitude,
    attitude_setpoint_t* attitude_sp,
    rate_control_output_t* rate_output) {
    
    if (current_attitude == NULL || attitude_sp == NULL || rate_output == NULL) {
        return;
    }
    
    float dt = 0.0025f;  /* 400 Hz control loop */
    
    /* ====================================================================
     * OUTER LOOP: ATTITUDE ERROR
     * ==================================================================== */
    
    float roll_error = attitude_sp->roll - current_attitude->roll;
    float pitch_error = attitude_sp->pitch - current_attitude->pitch;
    float yaw_error = attitude_sp->yaw - current_attitude->yaw;
    
    /* Wrap yaw error to [-pi, pi] */
    while (yaw_error > PI) yaw_error -= TWO_PI;
    while (yaw_error < -PI) yaw_error += TWO_PI;
    
    /* ====================================================================
     * OUTER LOOP: COMPUTE RATE SETPOINTS
     * ==================================================================== */
    
    float roll_rate_sp = pid_update(&g_att_ctrl.roll_att, roll_error, dt);
    float pitch_rate_sp = pid_update(&g_att_ctrl.pitch_att, pitch_error, dt);
    float yaw_rate_sp = pid_update(&g_att_ctrl.yaw_att, yaw_error, dt);
    
    /* ====================================================================
     * INNER LOOP: RATE ERROR
     * ==================================================================== */
    
    float roll_rate_error = roll_rate_sp - current_attitude->roll_rate;
    float pitch_rate_error = pitch_rate_sp - current_attitude->pitch_rate;
    float yaw_rate_error = yaw_rate_sp - current_attitude->yaw_rate;
    
    /* ====================================================================
     * INNER LOOP: COMPUTE MOTOR COMMANDS
     * ==================================================================== */
    
    rate_output->roll_rate_cmd = pid_update(&g_att_ctrl.roll_rate, roll_rate_error, dt);
    rate_output->pitch_rate_cmd = pid_update(&g_att_ctrl.pitch_rate, pitch_rate_error, dt);
    rate_output->yaw_rate_cmd = pid_update(&g_att_ctrl.yaw_rate, yaw_rate_error, dt);
    
    /* Throttle: pass through from setpoint */
    rate_output->throttle_cmd = attitude_sp->throttle;
}

/* ============================================================================
 * MOTOR MIXER
 * ========================================================================== */

void motor_mixer_update(rate_control_output_t* rate_cmd, motor_output_t* output) {
    if (rate_cmd == NULL || output == NULL) {
        return;
    }
    
    /* Motor mixer: converts angular rate commands to motor thrusts
     * 
     * For quadcopter X configuration:
     * 
     *     1   2
     *      \ /
     *       X
     *      / \
     *     3   4
     * 
     * Motor 1: Front-right (CW)
     * Motor 2: Rear-left (CCW)
     * Motor 3: Front-left (CCW)
     * Motor 4: Rear-right (CW)
     * 
     * Thrust mixing:
     * T1 = throttle + roll_cmd + pitch_cmd - yaw_cmd
     * T2 = throttle - roll_cmd - pitch_cmd - yaw_cmd
     * T3 = throttle - roll_cmd + pitch_cmd + yaw_cmd
     * T4 = throttle + roll_cmd - pitch_cmd + yaw_cmd
     */
    
    /* Convert rate commands to motor commands (normalized 0-1) */
    float roll_mix = rate_cmd->roll_rate_cmd;    /* ±1 for max roll */
    float pitch_mix = rate_cmd->pitch_rate_cmd;
    float yaw_mix = rate_cmd->yaw_rate_cmd;
    float throttle = rate_cmd->throttle_cmd;
    
    /* Ensure throttle is in valid range */
    if (throttle > 1.0f) throttle = 1.0f;
    if (throttle < 0.0f) throttle = 0.0f;
    
    /* Calculate motor thrusts */
    float m1 = throttle + roll_mix + pitch_mix - yaw_mix;
    float m2 = throttle - roll_mix - pitch_mix - yaw_mix;
    float m3 = throttle - roll_mix + pitch_mix + yaw_mix;
    float m4 = throttle + roll_mix - pitch_mix + yaw_mix;
    
    /* Desaturate if any motor exceeds limits */
    float max_motor = fmaxf(fmaxf(m1, m2), fmaxf(m3, m4));
    if (max_motor > 1.0f) {
        m1 /= max_motor;
        m2 /= max_motor;
        m3 /= max_motor;
        m4 /= max_motor;
    }
    
    /* Ensure minimum throttle to prevent motor stall */
    float min_throttle = 0.05f;  /* 5% minimum */
    if (m1 < min_throttle) m1 = min_throttle;
    if (m2 < min_throttle) m2 = min_throttle;
    if (m3 < min_throttle) m3 = min_throttle;
    if (m4 < min_throttle) m4 = min_throttle;
    
    /* Convert to PWM (1000-2000 µs) */
    output->pwm[0] = (uint16_t)(1000 + m1 * 1000);  /* Motor 1 */
    output->pwm[1] = (uint16_t)(1000 + m2 * 1000);  /* Motor 2 */
    output->pwm[2] = (uint16_t)(1000 + m3 * 1000);  /* Motor 3 */
    output->pwm[3] = (uint16_t)(1000 + m4 * 1000);  /* Motor 4 */
    
    /* Motors 5-8: auxiliary (fixed wing surfaces or additional props) */
    for (int i = 4; i < 16; i++) {
        output->pwm[i] = 1500;  /* Center position for servos */
    }
    
    /* Optionally populate DShot values */
    output->dshot[0] = (uint16_t)(m1 * 2048);
    output->dshot[1] = (uint16_t)(m2 * 2048);
    output->dshot[2] = (uint16_t)(m3 * 2048);
    output->dshot[3] = (uint16_t)(m4 * 2048);
}
