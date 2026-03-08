/**
 * @file sitl_main.c
 * @brief SITL (Software-In-The-Loop) simulation entry point
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#include "flight_controller.h"
#include "drivers/sensor_manager.h"
#include "modules/ekf/ekf_sensor_fusion.h"

/* ============================================================================
 * SIMULATION STATE
 * ========================================================================== */

typedef struct {
    double position_x;      /* NED frame (meters) */
    double position_y;
    double position_z;
    double velocity_x;
    double velocity_y;
    double velocity_z;
    float roll;             /* Attitude (radians) */
    float pitch;
    float yaw;
    float roll_rate;        /* Angular rates */
    float pitch_rate;
    float yaw_rate;
    float throttle;         /* Motor commands */
} physics_state_t;

static physics_state_t g_physics;
static uint32_t g_sim_tick = 0;
static double g_sim_time = 0.0;

/* ============================================================================
 * SENSOR SIMULATION
 * ========================================================================== */

void sim_update_physics(float dt) {
    /* Simple double-integrator physics model */
    
    /* Update velocity from throttle (simplified aerodynamics) */
    float thrust = g_physics.throttle * 20.0f;  /* 0-20 m/s² acceleration */
    g_physics.velocity_z -= (thrust - 9.81f) * dt;
    
    /* Update position from velocity */
    g_physics.position_x += g_physics.velocity_x * dt;
    g_physics.position_y += g_physics.velocity_y * dt;
    g_physics.position_z += g_physics.velocity_z * dt;
    
    /* Ground collision detection */
    if (g_physics.position_z > 0.0) {
        g_physics.position_z = 0.0;
        g_physics.velocity_z = 0.0;
    }
    
    /* Update attitude from angular rates */
    g_physics.roll += g_physics.roll_rate * dt;
    g_physics.pitch += g_physics.pitch_rate * dt;
    g_physics.yaw += g_physics.yaw_rate * dt;
}

void sim_generate_sensor_data(imu_data_t* imu, gnss_data_t* gnss) {
    if (imu == NULL || gnss == NULL) return;
    
    /* Generate IMU data (synthetic measurements with noise) */
    float accel_x = -9.81f * sinf(g_physics.pitch);
    float accel_y = 9.81f * sinf(g_physics.roll) * cosf(g_physics.pitch);
    float accel_z = 9.81f * cosf(g_physics.roll) * cosf(g_physics.pitch);
    
    /* Add small noise */
    float noise_scale = 0.01f;
    accel_x += ((rand() % 100) - 50) * noise_scale;
    accel_y += ((rand() % 100) - 50) * noise_scale;
    accel_z += ((rand() % 100) - 50) * noise_scale;
    
    imu->accel_x = accel_x;
    imu->accel_y = accel_y;
    imu->accel_z = accel_z;
    imu->gyro_x = g_physics.roll_rate;
    imu->gyro_y = g_physics.pitch_rate;
    imu->gyro_z = g_physics.yaw_rate;
    imu->temperature = 25.0f;
    imu->timestamp_us = g_sim_tick * 1000;  /* Convert to microseconds */
    
    /* Generate GNSS data */
    gnss->latitude = 0.0;   /* Placeholder */
    gnss->longitude = 0.0;
    gnss->altitude = -g_physics.position_z;  /* Convert NED to MSL */
    gnss->velocity_n = g_physics.velocity_x;
    gnss->velocity_e = g_physics.velocity_y;
    gnss->velocity_d = g_physics.velocity_z;
    gnss->fix_type = GPS_FIX_RTK_FIXED;
    gnss->num_satellites = 15;
    gnss->hdop = 0.8f;
    gnss->vdop = 1.0f;
    gnss->timestamp_us = g_sim_tick * 1000;
}

/* ============================================================================
 * MAIN SIMULATION LOOP
 * ========================================================================== */

int main(int argc, char* argv[]) {
    printf("=== UCAV Flight Controller SITL Simulation ===\n");
    printf("Initializing flight controller...\n");
    
    /* Initialize flight controller */
    if (!flight_controller_init()) {
        fprintf(stderr, "ERROR: Flight controller initialization failed\n");
        return 1;
    }
    
    printf("Flight controller initialized successfully\n");
    printf("Starting simulation loop...\n\n");
    
    /* Initialize physics state */
    memset(&g_physics, 0, sizeof(physics_state_t));
    g_physics.position_z = -100.0;  /* Start at 100m altitude */
    g_physics.throttle = 0.0f;
    
    /* Simulation parameters */
    float sim_dt = 0.001f;  /* 1 kHz */
    uint32_t sim_duration_steps = 100000;  /* 100 seconds */
    
    printf("Simulation parameters:\n");
    printf("  Duration: %.1f seconds\n", sim_duration_steps * sim_dt);
    printf("  Time step: %.4f ms\n", sim_dt * 1000.0);
    printf("  Loop rate: %.0f Hz\n\n", 1.0f / sim_dt);
    
    /* Main simulation loop */
    for (uint32_t step = 0; step < sim_duration_steps; step++) {
        g_sim_tick++;
        g_sim_time += sim_dt;
        
        /* Update physics */
        sim_update_physics(sim_dt);
        
        /* Every 100 Hz (10 ms), run main control loop */
        if ((step % 10) == 0) {
            
            /* TODO: Inject sensor data and run control algorithms */
            
            /* Print telemetry every 1 second */
            if ((step % 1000) == 0) {
                state_vector_t* state = flight_controller_get_state();
                printf("t=%.1fs: ", g_sim_time);
                printf("alt=%.1fm, ", -g_physics.position_z);
                printf("roll=%.1f°, pitch=%.1f°, yaw=%.1f°\n",
                    g_physics.roll * 180.0f / 3.14159f,
                    g_physics.pitch * 180.0f / 3.14159f,
                    g_physics.yaw * 180.0f / 3.14159f
                );
            }
        }
    }
    
    printf("\n=== Simulation Complete ===\n");
    printf("Final state:\n");
    printf("  Position: %.1f m NED\n", g_physics.position_z);
    printf("  Attitude: R=%.1f P=%.1f Y=%.1f deg\n",
        g_physics.roll * 180.0f / 3.14159f,
        g_physics.pitch * 180.0f / 3.14159f,
        g_physics.yaw * 180.0f / 3.14159f
    );
    
    return 0;
}
