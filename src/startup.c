/**
 * @file startup.c
 * @brief ARM Cortex-M7 startup code
 * @author Aerospace Systems Engineering
 * @date March 2026
 */

#include <stdint.h>

/* Memory sections (from linker script) */
extern uint32_t _stext;
extern uint32_t _etext;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;
extern uint32_t _stack_top;

/* Forward declaration of main */
extern int main(void);

/* Exception handlers */
extern void Reset_Handler(void);
extern void HardFault_Handler(void);
extern void UsageFault_Handler(void);
extern void MemManage_Handler(void);
extern void BusFault_Handler(void);

/* Cortex-M7 exception table */
#define WEAK __attribute__((weak))

WEAK void NMI_Handler(void) { while(1); }
WEAK void SysTick_Handler(void) { while(1); }
WEAK void PendSV_Handler(void) { while(1); }
WEAK void SVCall_Handler(void) { while(1); }

/* Interrupt handlers for STM32H7 peripherals */
WEAK void EXTI0_IRQHandler(void) { while(1); }
WEAK void EXTI1_IRQHandler(void) { while(1); }
WEAK void USART1_IRQHandler(void) { while(1); }
WEAK void USART2_IRQHandler(void) { while(1); }
WEAK void USART3_IRQHandler(void) { while(1); }
WEAK void SPI1_IRQHandler(void) { while(1); }
WEAK void SPI2_IRQHandler(void) { while(1); }
WEAK void TIM1_UP_IRQHandler(void) { while(1); }
WEAK void TIM3_IRQHandler(void) { while(1); }

/* Vector table (placed at start of FLASH) */
typedef struct {
    uint32_t top_of_stack;
    void (*reset_handler)(void);
    void (*nmi_handler)(void);
    void (*hardfault_handler)(void);
    void (*memmanage_handler)(void);
    void (*busfault_handler)(void);
    void (*usagefault_handler)(void);
    void (*reserved[4])(void);
    void (*svcall_handler)(void);
    void (*pendsv_handler)(void);
    void (*systick_handler)(void);
} vector_table_t;

__attribute__((section(".vectors")))
vector_table_t g_vector_table = {
    .top_of_stack = (uint32_t)&_stack_top,
    .reset_handler = Reset_Handler,
    .nmi_handler = NMI_Handler,
    .hardfault_handler = HardFault_Handler,
    .memmanage_handler = MemManage_Handler,
    .busfault_handler = BusFault_Handler,
    .usagefault_handler = UsageFault_Handler,
    .svcall_handler = SVCall_Handler,
    .pendsv_handler = PendSV_Handler,
    .systick_handler = SysTick_Handler,
};

/* Minimal startup code */
__attribute__((noreturn))
void startup_init(void) {
    /* Copy initialized data section */
    uint32_t* src = &_etext;
    uint32_t* dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }
    
    /* Clear BSS section */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }
    
    /* Initialize floating-point unit */
    __asm__ volatile (
        "ldr r0, =0xE000ED88\n"  /* CPACR address */
        "ldr r1, [r0]\n"
        "orr r1, r1, #0xF00000\n"  /* Enable CP10 and CP11 */
        "str r1, [r0]\n"
        "dsb\n"
        "isb\n"
    );
    
    /* Call main */
    main();
    
    /* Should never reach here */
    while (1) {
        __asm__("wfi");  /* Wait for interrupt */
    }
}
