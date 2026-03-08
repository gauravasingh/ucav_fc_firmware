/**
 * STM32H745 Linker Script
 * Dual-core ARM Cortex-M7 (primary) + M4 (secondary)
 * 
 * Memory Layout:
 * - FLASH: 2 MB @ 0x08000000 (primary core code + constants)
 * - SRAM1: 512 KB @ 0x20000000 (primary core data + heap/stack)
 * - SRAM2: 256 KB @ 0x20080000 (shared RAM or secondary core)
 * - DTCM: 128 KB @ 0x20000000 (tightly-coupled data memory, fast)
 * - ITCM: 64 KB (instruction TCM, not used for data)
 */

MEMORY
{
    /* Flash memory for primary core (STM32H745) */
    FLASH_PRIMARY (rx)  : ORIGIN = 0x08000000, LENGTH = 2048K
    
    /* DTCM - Data Tightly Coupled Memory (fastest RAM) */
    DTCM (rwx)         : ORIGIN = 0x20000000, LENGTH = 128K
    
    /* SRAM1 - Main system RAM */
    SRAM1 (rwx)        : ORIGIN = 0x20020000, LENGTH = 384K
    
    /* SRAM2 - Secondary RAM (can be used for secondary core or shared data) */
    SRAM2 (rwx)        : ORIGIN = 0x20080000, LENGTH = 256K
    
    /* SRAM3 - Backup RAM */
    SRAM3 (rwx)        : ORIGIN = 0x200C0000, LENGTH = 256K
}

/* Define output sections */
SECTIONS
{
    /* Vector table in FLASH - must be first */
    .vector_table :
    {
        KEEP(*(.vector_table))
    } > FLASH_PRIMARY
    
    /* Text section - executable code */
    .text :
    {
        *(.text*)
        *(.rodata*)
        *(.eh_frame)
        . = ALIGN(4);
        _etext = .;
    } > FLASH_PRIMARY
    
    /* Read-only data section */
    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
        . = ALIGN(4);
    } > FLASH_PRIMARY
    
    /* ARM exception unwinding information */
    .ARM.exidx :
    {
        *(.ARM.exidx*)
        . = ALIGN(4);
    } > FLASH_PRIMARY
    
    /* Initialized data section - copied from FLASH to DTCM at startup */
    .data :
    {
        _sdata = .;
        *(.data)
        *(.data.*)
        . = ALIGN(4);
        _edata = .;
    } > DTCM AT > FLASH_PRIMARY
    
    /* FastCopy section - performance-critical data in DTCM */
    .fastcopy :
    {
        *(.fastcopy)
        . = ALIGN(4);
    } > DTCM AT > FLASH_PRIMARY
    
    /* Uninitialized data section - zeroed at startup */
    .bss :
    {
        _sbss = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > DTCM
    
    /* Heap for dynamic memory allocation */
    .heap :
    {
        _heap_start = .;
        . += 65536;  /* 64 KB heap */
        _heap_end = .;
    } > SRAM1
    
    /* Stack section (grows downward) */
    .stack :
    {
        _stack_end = .;
        . += 16384;  /* 16 KB stack */
        _stack_start = .;
    } > SRAM1
    
    /* Shared data section for inter-core communication */
    .shared :
    {
        *(.shared)
        . = ALIGN(4);
    } > SRAM2
    
    /* Instrumentation Trace Macrocell (ITM) buffer for debugging */
    .itm_buffer :
    {
        *(.itm_buffer)
        . = ALIGN(4);
    } > SRAM3
    
    /* Discard unused sections */
    /DISCARD/ :
    {
        *(.note.GNU-stack)
        *(.gnu_attributes)
    }
}

/* Compute load region addresses */
_sidata = LOADADDR(.data);
_siddata = LOADADDR(.data);
_sisbss = LOADADDR(.bss);

/* Define symbols for C code */
__stack_top = ADDR(.stack) + SIZEOF(.stack);
