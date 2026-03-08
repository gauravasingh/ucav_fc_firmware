/**
 * @file failsafe_manager.h
 * @brief Safety and failsafe system
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef FAILSAFE_MANAGER_H
#define FAILSAFE_MANAGER_H

#include "../common_types.h"

bool failsafe_manager_init(void);

failsafe_reason_enum_t failsafe_manager_update(
    state_vector_t* state,
    gnss_data_t* gnss,
    bool airspeed_ok
);

#endif /* FAILSAFE_MANAGER_H */
