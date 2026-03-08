/**
 * @file main.c
 * @brief Flight controller main entry point
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include "flight_controller.h"
#include "drivers/sensor_manager.h"
#include <string.h>

/* ============================================================================
 * RTOS SCHEDULING (simplified timer-based for bare metal)
 * ========================================================================== */

volatile uint32_t g_system_tick_ms = 0;
volatile uint8_t g_task_flags = 0;

#define TASK_FAST_UPDATE    0x01  /* 400 Hz */
#define TASK_UPDATE         0x02  /* 100 Hz */
#define TASK_COMMS          0x04  /* 10 Hz */

/* System tick ISR (1 kHz) */
void SysTick_Handler(void) {
    g_system_tick_ms++;
    
    /* 400 Hz fast update (every 2.5 ms) */
    if ((g_system_tick_ms % 3) == 0) {
        g_task_flags |= TASK_FAST_UPDATE;
    }
    
    /* 100 Hz main loop (every 10 ms) */
    if ((g_system_tick_ms % 10) == 0) {
        g_task_flags |= TASK_UPDATE;
    }
    
    /* 10 Hz comms (every 100 ms) */
    if ((g_system_tick_ms % 100) == 0) {
        g_task_flags |= TASK_COMMS;
    }
}

/* ============================================================================
 * MAIN APPLICATION
 * ========================================================================== */

int main(void) {
    /* Initialize system */
    if (!flight_controller_init()) {
        /* Blink error LED or transmit error */
        while (1);
    }
    
    /* Perform preflight checks */
    if (!flight_controller_preflight_check()) {
        /* Continue but log warning */
    }
    
    /* Main scheduler loop */
    while (1) {
        /* 400 Hz Fast update (attitude control) */
        if (g_task_flags & TASK_FAST_UPDATE) {
            g_task_flags &= ~TASK_FAST_UPDATE;
            flight_controller_fast_update();
        }
        
        /* 100 Hz Main update (sensor fusion, navigation) */
        if (g_task_flags & TASK_UPDATE) {
            g_task_flags &= ~TASK_UPDATE;
            flight_controller_update();
        }
        
        /* 10 Hz Communications/Telemetry */
        if (g_task_flags & TASK_COMMS) {
            g_task_flags &= ~TASK_COMMS;
            /* Handle incoming MAVLink commands */
            /* Transmit telemetry to GCS */
        }
        
        /* Low-priority background tasks */
        /* Memory diagnostics, parameter updates, logging, etc. */
    }
    
    return 0;
}

/* ============================================================================
 * BOARD INITIALIZATION (STM32-specific)
 * ========================================================================== */

/* Minimal startup code for bare metal */
/* In production, would use HAL or STM32CubeMX generated code */

extern uint32_t _data_lma;
extern uint32_t _data;
extern uint32_t _data_len;
extern uint32_t _bss;
extern uint32_t _bss_len;
extern uint32_t _stack_top;

void Reset_Handler(void) {
    /* Copy initialized data from FLASH to RAM */
    uint32_t* src = &_data_lma;
    uint32_t* dst = &_data;
    while (dst < (&_data + &_data_len)) {
        *dst++ = *src++;
    }
    
    /* Clear BSS segment */
    dst = &_bss;
    while (dst < (&_bss + &_bss_len)) {
        *dst++ = 0;
    }
    
    /* Call main application */
    main();
    
    /* Should never reach here */
    while (1);
}

/* Hard Fault Handler */
void HardFault_Handler(void) {
    /* Log crash information to data logger */
    /* Trigger watchdog for recovery */
    while (1);
}

/* Usage Fault Handler */
void UsageFault_Handler(void) {
    while (1);
}

/* Memory Management Fault Handler */
void MemManage_Handler(void) {
    while (1);
}

/* Bus Fault Handler */
void BusFault_Handler(void) {
    while (1);
}
