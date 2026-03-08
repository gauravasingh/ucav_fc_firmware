@echo off
REM build.bat - Build script for UCAV Flight Controller Firmware (Windows)

setlocal enabledelayedexpansion

set "BUILD_DIR=build"
set "TARGET_BOARD=%1" 
if "!TARGET_BOARD!"=="" set "TARGET_BOARD=stm32h745"
set "BUILD_TYPE=%2"
if "!BUILD_TYPE!"=="" set "BUILD_TYPE=Release"
set "PARALLEL_JOBS=%3"
if "!PARALLEL_JOBS!"=="" set "PARALLEL_JOBS=4"

echo ============= UCAV Flight Controller Build System =============
echo Target Board: !TARGET_BOARD!
echo Build Type:  !BUILD_TYPE!
echo Jobs:        !PARALLEL_JOBS!
echo.

REM Check prerequisites
echo Checking prerequisites...

where /q arm-none-eabi-gcc
if errorlevel 1 (
    echo ERROR: arm-none-eabi-gcc not found
    echo Install from: https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm
    exit /b 1
)
for /f "tokens=*" %%i in ('arm-none-eabi-gcc --version ^| findstr /R ".*"') do (
    echo [OK] %%i
    goto :next1
)
:next1

where /q cmake
if errorlevel 1 (
    echo ERROR: cmake not found
    echo Install from: https://cmake.org/download/
    exit /b 1
)
for /f "tokens=*" %%i in ('cmake --version ^| findstr /R ".*"') do (
    echo [OK] %%i
    goto :next2
)
:next2

echo.

REM Create build directory
if not exist "!BUILD_DIR!" (
    echo Creating build directory...
    mkdir "!BUILD_DIR!"
)

cd /d "!BUILD_DIR!"

REM Configure CMake
echo Configuring CMake...
cmake .. ^
    -DTARGET_BOARD=!TARGET_BOARD! ^
    -DCMAKE_BUILD_TYPE=!BUILD_TYPE! ^
    -G "Unix Makefiles"

if errorlevel 1 (
    echo ERROR: CMake configuration failed
    exit /b 1
)
echo [OK] CMake configured
echo.

REM Build
echo Building firmware...
cmake --build . --parallel !PARALLEL_JOBS!

if errorlevel 1 (
    echo ERROR: Build failed
    exit /b 1
)
echo [OK] Build successful
echo.

REM Display output files
echo Build artifacts:
if exist "ucav_fc_firmware.elf" (
    for %%F in ("ucav_fc_firmware.elf") do (
        echo [OK] ucav_fc_firmware.elf (%%~zF bytes^)
    )
)
if exist "ucav_fc_firmware.bin" (
    for %%F in ("ucav_fc_firmware.bin") do (
        echo [OK] ucav_fc_firmware.bin (%%~zF bytes^)
    )
)

echo.
echo ============= Build Complete =============
echo.
echo Next steps:
echo   1. For hardware flashing:
echo      OpenOCD or STM32CubeProgrammer
echo   2. For testing:
echo      test_ekf.exe or ucav_fc_sitl.exe
echo.

cd ..
