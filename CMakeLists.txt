cmake_minimum_required(VERSION 3.10)

project(ucav_fc_firmware C CXX ASM)

# ============================================================================
# COMPILER AND TOOLCHAIN
# ============================================================================

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)

set(CMAKE_C_FLAGS "-mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fdata-sections -ffunction-sections")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -Werror")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -DNDEBUG")

set(CMAKE_EXE_LINKER_FLAGS "-Wl,--gc-sections,--relax")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--print-memory-usage")

# ============================================================================
# INCLUDE DIRECTORIES
# ============================================================================

include_directories(
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/drivers
    ${PROJECT_SOURCE_DIR}/src/modules
    ${PROJECT_SOURCE_DIR}/src/modules/ekf
    ${PROJECT_SOURCE_DIR}/src/modules/control
    ${PROJECT_SOURCE_DIR}/src/modules/navigator
    ${PROJECT_SOURCE_DIR}/src/modules/safety
    ${PROJECT_SOURCE_DIR}/src/modules/comms
)

# ============================================================================
# SOURCE FILES
# ============================================================================

set(SOURCES
    src/flight_controller.c
    src/drivers/sensor_manager.c
    src/modules/ekf/ekf_sensor_fusion.c
    src/modules/control/attitude_controller.c
    src/modules/control/position_controller.c
    src/modules/navigator/autopilot.c
    src/modules/safety/failsafe_manager.c
    src/modules/comms/mavlink_handler.c
)

# ============================================================================
# BOARD-SPECIFIC CONFIGURATION
# ============================================================================

set(TARGET_BOARD "stm32h745" CACHE STRING "Target flight controller board")

if(TARGET_BOARD STREQUAL "stm32h745")
    include(${PROJECT_SOURCE_DIR}/config/stm32h745.cmake)
elseif(TARGET_BOARD STREQUAL "pixhawk_v5")
    include(${PROJECT_SOURCE_DIR}/config/pixhawk_v5.cmake)
else()
    message(FATAL_ERROR "Unknown target board: ${TARGET_BOARD}")
endif()

# ============================================================================
# BUILD EXECUTABLE
# ============================================================================

add_executable(ucav_fc_firmware.elf
    src/startup.c
    src/main.c
    ${SOURCES}
)

target_link_libraries(ucav_fc_firmware.elf
    ${BOARD_LIBS}
    ${LINKER_SCRIPT}
)

# ============================================================================
# BUILD ARTIFACTS
# ============================================================================

add_custom_command(TARGET ucav_fc_firmware.elf POST_BUILD
    COMMAND arm-none-eabi-objcopy -O binary 
            ucav_fc_firmware.elf ucav_fc_firmware.bin
    COMMAND arm-none-eabi-objdump -S ucav_fc_firmware.elf > ucav_fc_firmware.dis
    COMMAND arm-none-eabi-size ucav_fc_firmware.elf
    COMMENT "Generating firmware binary and listings"
)

# ============================================================================
# UNIT TESTS (optional)
# ============================================================================

if(BUILD_TESTS)
    add_subdirectory(test)
endif()

# ============================================================================
# SIMULATION BUILD (SITL)
# ============================================================================

if(BUILD_SITL)
    message(STATUS "Building SITL simulation...")
    # Compile ARM code as x86-64 with mock HAL
    set(CMAKE_C_FLAGS "-O2 -Wall -Wextra -DSITL_BUILD")
    set(CMAKE_CXX_FLAGS "-O2 -Wall -Wextra -DSITL_BUILD")
    
    add_executable(ucav_fc_sitl
        ${SOURCES}
        test/sitl_main.c
        test/mock_hal.c
    )
    
    target_include_directories(ucav_fc_sitl PRIVATE test/)
endif()
