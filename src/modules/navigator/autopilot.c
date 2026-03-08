/**
 * @file autopilot.c
 * @brief Autopilot implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "autopilot.h"
#include <string.h>
#include <math.h>

typedef struct {
    mission_t current_mission;
    uint16_t current_waypoint_index;
    bool mission_active;
    position_state_t current_target;
} autopilot_state_t;

static autopilot_state_t g_autopilot;

/* Earth radius for distance calculations */
#define EARTH_RADIUS 6371000.0

bool autopilot_init(void) {
    memset(&g_autopilot, 0, sizeof(autopilot_state_t));
    g_autopilot.mission_active = false;
    return true;
}

static double deg_to_rad(double deg) {
    return deg * PI / 180.0;
}

static double haversine_distance(double lat1, double lon1, double lat2, double lon2) {
    double dlat = deg_to_rad(lat2 - lat1);
    double dlon = deg_to_rad(lon2 - lon1);
    
    double a = sinf(dlat / 2.0) * sinf(dlat / 2.0) +
               cosf(deg_to_rad(lat1)) * cosf(deg_to_rad(lat2)) *
               sinf(dlon / 2.0) * sinf(dlon / 2.0);
    
    double c = 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
    return EARTH_RADIUS * c;
}

static double bearing(double lat1, double lon1, double lat2, double lon2) {
    double dlon = deg_to_rad(lon2 - lon1);
    double y = sinf(dlon) * cosf(deg_to_rad(lat2));
    double x = cosf(deg_to_rad(lat1)) * sinf(deg_to_rad(lat2)) -
               sinf(deg_to_rad(lat1)) * cosf(deg_to_rad(lat2)) * cosf(dlon);
    double brng = atan2(y, x);
    return brng;
}

void autopilot_update(state_vector_t* state) {
    if (state == NULL) return;
    
    if (!g_autopilot.mission_active || !g_autopilot.current_mission.is_loaded) {
        return;
    }
    
    /* Get current waypoint */
    waypoint_t* current_wp = &g_autopilot.current_mission.waypoints[
        g_autopilot.current_waypoint_index
    ];
    
    /* Calculate distance to waypoint */
    double distance_to_wp = haversine_distance(
        state->position.latitude,
        state->position.longitude,
        current_wp->latitude,
        current_wp->longitude
    );
    
    /* Waypoint acceptance radius: 20 meters */
    float wp_radius = 20.0f;
    
    /* Check if waypoint reached */
    if (distance_to_wp < wp_radius) {
        /* Advance to next waypoint */
        autopilot_advance_waypoint();
    }
    
    /* Update position target */
    g_autopilot.current_target.latitude = current_wp->latitude;
    g_autopilot.current_target.longitude = current_wp->longitude;
    g_autopilot.current_target.altitude = current_wp->altitude;
}

void autopilot_get_position_target(position_state_t* target) {
    if (target == NULL) return;
    
    memcpy(target, &g_autopilot.current_target, sizeof(position_state_t));
}

bool autopilot_load_mission(mission_t* mission) {
    if (mission == NULL || !mission->is_loaded) {
        return false;
    }
    
    memcpy(&g_autopilot.current_mission, mission, sizeof(mission_t));
    g_autopilot.current_waypoint_index = 0;
    g_autopilot.mission_active = true;
    
    return true;
}

void autopilot_advance_waypoint(void) {
    if (g_autopilot.current_waypoint_index < g_autopilot.current_mission.num_waypoints - 1) {
        g_autopilot.current_waypoint_index++;
    } else {
        /* Mission complete, return home or loiter */
        g_autopilot.mission_active = false;
    }
}
