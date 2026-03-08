/**
 * @file attitude_controller.h
 * @brief Attitude control loop (400 Hz)
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef ATTITUDE_CONTROLLER_H
#define ATTITUDE_CONTROLLER_H

#include "../common_types.h"

/**
 * Initialize attitude controller with PID gains
 */
bool attitude_controller_init(parameters_t* params);

/**
 * Update attitude controller
 * Cascaded control: outer loop (attitude) and inner loop (rate)
 */
void attitude_controller_update(
    attitude_state_t* current_attitude,
    attitude_setpoint_t* attitude_sp,
    rate_control_output_t* rate_output
);

/**
 * Motor mixer: converts rate commands to motor PWM outputs
 */
void motor_mixer_update(rate_control_output_t* rate_cmd, motor_output_t* output);

#endif /* ATTITUDE_CONTROLLER_H */
