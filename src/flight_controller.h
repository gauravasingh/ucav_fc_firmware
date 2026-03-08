/**
 * @file flight_controller.h
 * @brief Main flight controller module
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef FLIGHT_CONTROLLER_H
#define FLIGHT_CONTROLLER_H

#include "common_types.h"

/* ============================================================================
 * INIT FUNCTIONS
 * ========================================================================== */

/**
 * Initialize the flight controller system
 * @return true if initialization successful
 */
bool flight_controller_init(void);

/**
 * Perform system startup checks
 * @return true if all checks pass
 */
bool flight_controller_preflight_check(void);

/* ============================================================================
 * MAIN CONTROL LOOP
 * ========================================================================== */

/**
 * Main flight control update function (called at 100 Hz)
 * Orchestrates sensor reading, state estimation, control, and motor output
 */
void flight_controller_update(void);

/**
 * Low-level motor control update (called at 400 Hz)
 * High-frequency attitude control loop
 */
void flight_controller_fast_update(void);

/* ============================================================================
 * STATE GETTERS
 * ========================================================================== */

/**
 * Get current system state
 */
state_vector_t* flight_controller_get_state(void);

/**
 * Get current system status
 */
system_state_t* flight_controller_get_system_status(void);

/**
 * Get motor outputs
 */
motor_output_t* flight_controller_get_motor_output(void);

/* ============================================================================
 * COMMAND INTERFACE
 * ========================================================================== */

/**
 * Set desired flight mode
 */
void flight_controller_set_mode(flight_mode_enum_t mode);

/**
 * Arm or disarm aircraft
 */
void flight_controller_set_armed(bool armed);

/**
 * Set attitude setpoint (for manual/stabilize modes)
 */
void flight_controller_set_attitude_target(attitude_setpoint_t* target);

/**
 * Set position target (for AUTO mode)
 */
void flight_controller_set_position_target(position_state_t* target);

/**
 * Set throttle command (for manual mode)
 */
void flight_controller_set_throttle(float throttle);

#endif /* FLIGHT_CONTROLLER_H */
