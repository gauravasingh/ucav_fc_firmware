/**
 * @file mavlink_handler.h
 * @brief MAVLink protocol handler
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#ifndef MAVLINK_HANDLER_H
#define MAVLINK_HANDLER_H

#include "../common_types.h"

bool mavlink_handler_init(void);

void mavlink_send_heartbeat(system_state_t* status);
void mavlink_send_attitude(attitude_state_t* attitude);
void mavlink_send_position(position_state_t* position);
void mavlink_send_gps(gnss_data_t* gnss);
void mavlink_send_status_text(const char* text);

void mavlink_process_incoming(void);

#endif /* MAVLINK_HANDLER_H */
