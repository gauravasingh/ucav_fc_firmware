/**
 * @file mavlink_handler.c
 * @brief MAVLink communications implementation
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "mavlink_handler.h"
#include <stdio.h>
#include <string.h>

/* MAVLink packet buffer */
typedef struct {
    uint8_t buffer[256];
    uint16_t length;
} mavlink_buffer_t;

static mavlink_buffer_t g_tx_buffer;

bool mavlink_handler_init(void) {
    memset(&g_tx_buffer, 0, sizeof(mavlink_buffer_t));
    /* TODO: Initialize UART for telemetry */
    return true;
}

/* Simple MAVLink packet serializer (v1.0 format) */
static void mavlink_write_uint8(uint8_t* buf, uint16_t* pos, uint8_t value) {
    buf[*pos] = value;
    (*pos)++;
}

static void mavlink_write_uint16(uint8_t* buf, uint16_t* pos, uint16_t value) {
    buf[*pos] = value & 0xFF;
    buf[*pos + 1] = (value >> 8) & 0xFF;
    *pos += 2;
}

static void mavlink_write_float(uint8_t* buf, uint16_t* pos, float value) {
    uint32_t* p = (uint32_t*)&value;
    buf[*pos] = (*p) & 0xFF;
    buf[*pos + 1] = (*p >> 8) & 0xFF;
    buf[*pos + 2] = (*p >> 16) & 0xFF;
    buf[*pos + 3] = (*p >> 24) & 0xFF;
    *pos += 4;
}

static void mavlink_write_double(uint8_t* buf, uint16_t* pos, double value) {
    uint64_t* p = (uint64_t*)&value;
    for (int i = 0; i < 8; i++) {
        buf[*pos + i] = ((*p) >> (i * 8)) & 0xFF;
    }
    *pos += 8;
}

/* MAVLink HEARTBEAT (Message ID 0) */
void mavlink_send_heartbeat(system_state_t* status) {
    if (status == NULL) return;
    
    uint16_t payload_len = 9;
    uint8_t payload[256];
    uint16_t pos = 0;
    
    /* autopilot type: PX4 Autopilot (12) */
    mavlink_write_uint8(payload, &pos, 12);
    /* type: QUADROTOR (2) */
    mavlink_write_uint8(payload, &pos, 2);
    /* base_mode: various flags */
    uint8_t base_mode = 0;
    if (status->arm_state == ARM_STATE_ARMED) base_mode |= 0x80;
    mavlink_write_uint8(payload, &pos, base_mode);
    /* custom_mode */
    mavlink_write_uint32_t(payload, &pos, (uint32_t)status->mode);
    /* system_status */
    mavlink_write_uint8(payload, &pos, 0);  /* 0=ACTIVE */
    /* mavlink_version */
    mavlink_write_uint8(payload, &pos, 3);
    
    /* TODO: Compute checksum and send via UART */
}

/* Helper for write uint32 */
static void mavlink_write_uint32_t(uint8_t* buf, uint16_t* pos, uint32_t value) {
    buf[*pos] = value & 0xFF;
    buf[*pos + 1] = (value >> 8) & 0xFF;
    buf[*pos + 2] = (value >> 16) & 0xFF;
    buf[*pos + 3] = (value >> 24) & 0xFF;
    *pos += 4;
}

/* MAVLink ATTITUDE (Message ID 30) */
void mavlink_send_attitude(attitude_state_t* attitude) {
    if (attitude == NULL) return;
    
    /* Serialize ATTITUDE packet and send */
    /* In production, this would build proper MAVLink message with checksum */
}

/* MAVLink GPS_RAW_INT (Message ID 24) */
void mavlink_send_position(position_state_t* position) {
    if (position == NULL) return;
    
    /* Serialize position and send */
}

/* MAVLink GPS_RAW_INT */
void mavlink_send_gps(gnss_data_t* gnss) {
    if (gnss == NULL) return;
    
    /* Serialize GNSS data and send */
}

/* MAVLink STATUSTEXT (Message ID 253) */
void mavlink_send_status_text(const char* text) {
    if (text == NULL) return;
    
    /* Send status message to GCS for display */
    /* Example: Message about mode change, arm status, errors */
}

void mavlink_process_incoming(void) {
    /* TODO: Parse incoming MAVLink commands from GCS */
    /* Handle commands like: SET_MODE, ARM/DISARM, UPLOAD_MISSION, etc. */
}

/**
 * Data logger stub functions
 */

void data_logger_log_imu(imu_data_t* data) {
    /* TODO: Log IMU data to SD card or eMMC */
}

void data_logger_log_state(state_vector_t* state) {
    /* TODO: Log state vector to SD card */
}
