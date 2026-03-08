# STM32H745 Board Configuration

set(MCU_MODEL "STM32H745XIK")
set(MCU_FLASH "2M")
set(MCU_RAM "1M")

# Compiler flags for STM32H7
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DSTM32H745xx -DUSE_HAL_DRIVER")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -D__FPU_PRESENT=1 -D__FPU_USED=1")

# Linker script
set(LINKER_SCRIPT "-T${PROJECT_SOURCE_DIR}/config/stm32h745.ld")

# Board-specific libraries and sources
list(APPEND BOARD_LIBS
    # HAL drivers (STMicroelectronics)
    # Would include: stm32h7xx_hal, stm32h7xx_ll_*
)

# Optimization for flight critical code
set(CMAKE_C_FLAGS_RELEASE "-O3 -flto")

# Floating point support
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -mfpu=fpv5-sp-d16 -mfloat-abi=hard")

message(STATUS "Configuring for STM32H745")
message(STATUS "Flash: ${MCU_FLASH}, RAM: ${MCU_RAM}")
