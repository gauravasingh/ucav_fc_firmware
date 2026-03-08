/**
 * @file position_controller.h
 * @brief Position control (outer loop, 100 Hz)
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef POSITION_CONTROLLER_H
#define POSITION_CONTROLLER_H

#include "../common_types.h"

bool position_controller_init(parameters_t* params);

void position_controller_update(
    position_state_t* current_position,
    velocity_state_t* current_velocity,
    position_state_t* position_sp,
    attitude_setpoint_t* attitude_sp
);

#endif /* POSITION_CONTROLLER_H */
