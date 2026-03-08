/**
 * @file autopilot.h
 * @brief Autonomous mission planning and navigation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef AUTOPILOT_H
#define AUTOPILOT_H

#include "../common_types.h"

bool autopilot_init(void);

void autopilot_update(state_vector_t* state);

void autopilot_get_position_target(position_state_t* target);

bool autopilot_load_mission(mission_t* mission);

void autopilot_advance_waypoint(void);

#endif /* AUTOPILOT_H */
