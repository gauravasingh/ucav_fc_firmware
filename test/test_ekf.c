/**
 * @file test_ekf.c
 * @brief EKF unit tests
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include <stdio.h>
#include <math.h>
#include "modules/ekf/ekf_sensor_fusion.h"

void test_ekf_initialization(void) {
    printf("TEST: EKF Initialization\n");
    
    parameters_t params;
    memset(&params, 0, sizeof(parameters_t));
    params.gps_timeout_ms = 3000;
    
    if (ekf_init(&params)) {
        printf("  PASS: EKF initialized\n");
    } else {
        printf("  FAIL: EKF init failed\n");
    }
}

void test_ekf_predict(void) {
    printf("TEST: EKF Predict Step\n");
    
    parameters_t params;
    memset(&params, 0, sizeof(parameters_t));
    ekf_init(&params);
    
    imu_data_t imu;
    imu.accel_x = 0.0f;
    imu.accel_y = 0.0f;
    imu.accel_z = 9.81f;  /* Gravity */
    imu.gyro_x = 0.0f;
    imu.gyro_y = 0.0f;
    imu.gyro_z = 0.0f;
    imu.temperature = 25.0f;
    imu.timestamp_us = 0;
    
    ekf_predict(&imu);
    
    state_vector_t state;
    ekf_get_state(&state);
    
    printf("  State after predict:\n");
    printf("    Position: (%.2f, %.2f, %.2f)\n",
        state.position.latitude, state.position.longitude, state.position.altitude);
    printf("    Velocity: (%.2f, %.2f, %.2f)\n",
        state.velocity.v_north, state.velocity.v_east, state.velocity.v_down);
    printf("  PASS: Predict executed\n");
}

void test_ekf_compass_update(void) {
    printf("TEST: EKF Compass Update\n");
    
    parameters_t params;
    memset(&params, 0, sizeof(parameters_t));
    ekf_init(&params);
    
    float heading = 0.0f;  /* North */
    ekf_update_compass(heading);
    
    state_vector_t state;
    ekf_get_state(&state);
    
    printf("  Heading after compass update: %.2f rad (%.2f deg)\n",
        state.attitude.yaw,
        state.attitude.yaw * 180.0f / 3.14159f
    );
    printf("  PASS: Compass update executed\n");
}

void test_attitude_controller(void) {
    printf("TEST: Attitude Controller\n");
    
    parameters_t params;
    memset(&params, 0, sizeof(parameters_t));
    params.att_p_roll = 1.0f;
    params.att_i_roll = 0.0f;
    params.att_d_roll = 0.1f;
    params.att_p_pitch = 1.0f;
    params.att_i_pitch = 0.0f;
    params.att_d_pitch = 0.1f;
    params.att_p_yaw = 0.5f;
    params.att_i_yaw = 0.0f;
    params.att_d_yaw = 0.05f;
    
    if (attitude_controller_init(&params)) {
        printf("  PASS: Attitude controller initialized\n");
    } else {
        printf("  FAIL: Attitude controller init failed\n");
    }
    
    attitude_state_t current;
    memset(&current, 0, sizeof(attitude_state_t));
    
    attitude_setpoint_t sp;
    sp.roll = 0.1f;    /* 0.1 rad = ~5.7°*/
    sp.pitch = 0.0f;
    sp.yaw = 0.0f;
    sp.throttle = 0.5f;
    
    rate_control_output_t output;
    attitude_controller_update(&current, &sp, &output);
    
    printf("  Rate commands:\n");
    printf("    Roll rate: %.4f rad/s\n", output.roll_rate_cmd);
    printf("    Pitch rate: %.4f rad/s\n", output.pitch_rate_cmd);
    printf("    Yaw rate: %.4f rad/s\n", output.yaw_rate_cmd);
    printf("  PASS: Attitude control executed\n");
}

void test_motor_mixer(void) {
    printf("TEST: Motor Mixer\n");
    
    rate_control_output_t rate_cmd;
    rate_cmd.roll_rate_cmd = 0.1f;
    rate_cmd.pitch_rate_cmd = 0.0f;
    rate_cmd.yaw_rate_cmd = 0.0f;
    rate_cmd.throttle_cmd = 0.5f;
    
    motor_output_t output;
    motor_mixer_update(&rate_cmd, &output);
    
    printf("  Motor PWM outputs:\n");
    printf("    M1: %u µs\n", output.pwm[0]);
    printf("    M2: %u µs\n", output.pwm[1]);
    printf("    M3: %u µs\n", output.pwm[2]);
    printf("    M4: %u µs\n", output.pwm[3]);
    printf("  PASS: Motor mixer executed\n");
}

int main(int argc, char* argv[]) {
    printf("=== UCAV Flight Controller Unit Tests ===\n\n");
    
    test_ekf_initialization();
    printf("\n");
    
    test_ekf_predict();
    printf("\n");
    
    test_ekf_compass_update();
    printf("\n");
    
    test_attitude_controller();
    printf("\n");
    
    test_motor_mixer();
    printf("\n");
    
    printf("=== Test Suite Complete ===\n");
    return 0;
}
