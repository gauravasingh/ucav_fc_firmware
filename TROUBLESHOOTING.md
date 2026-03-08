# UCAV Flight Controller - Comprehensive Troubleshooting Guide

## Quick Reference

### Build Issues
| Problem | Solution |
|---------|----------|
| `arm-none-eabi-gcc: command not found` | Install GNU ARM toolchain |
| `cmake not found` | Install CMake 3.10+ |
| FLASH overflow (code too large) | Optimize with -O3, reduce buffer sizes |
| Linker errors (undefined reference) | Check CMakeLists.txt include paths |

### Deployment Issues
| Problem | Solution |
|---------|----------|
| ST-Link not recognized | Update ST-Link firmware, check USB cable |
| Flash verification failed | Erase chip completely, retry with slower clock |
| Board not responding | Check SWDIO/SWDCLK connections, verify power |

### Runtime Issues
| Problem | Solution |
|---------|----------|
| No telemetry output | Check UART baud rate, verify TX/RX pins |
| EKF divergence | Check sensor calibration, increase process noise |
| Motors not spinning | Verify PWM output, check ESC arming sequence |
| GPS not locking | Check antenna placement, wait for fix acquisition |

---

## Detailed Troubleshooting

### 1. Build System Issues

#### Problem: `arm-none-eabi-gcc: command not found`

**Cause**: GNU ARM toolchain not installed or not in PATH

**Solution**:
```bash
# Linux (Ubuntu/Debian)
sudo apt-get install build-essential git
sudo apt-get install arm-none-eabi-gcc arm-none-eabi-g++ arm-none-eabi-binutils arm-none-eabi-newlib

# macOS (Homebrew)
brew install arm-none-eabi-gcc

# Windows
# Download from: https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm
# Add to PATH: C:\Program Files\GNU Arm Embedded Toolchain\bin
```

**Verification**:
```bash
arm-none-eabi-gcc --version
# Should output: arm-none-eabi-gcc (GNU Tools for ARM Embedded Processors X.X.X)
```

---

#### Problem: `cmake not found`

**Cause**: CMake not installed or version < 3.10

**Solution**:
```bash
# Linux
sudo apt-get install cmake

# macOS
brew install cmake

# Windows
# Download from: https://cmake.org/download/
```

**Verification**:
```bash
cmake --version
# Should output: cmake version 3.10 or higher
```

---

#### Problem: FLASH memory overflow

**Error messages**:
```
ucav_fc_firmware.elf section `.text' will not fit in region `FLASH_PRIMARY'
region `FLASH_PRIMARY' overflowed by XXXX bytes
```

**Cause**: Compiled code exceeds 2 MB FLASH limit

**Solutions**:

1. **Increase optimization level** (CMakeLists.txt):
   ```cmake
   set(CMAKE_C_FLAGS_RELEASE "-O3 -flto -ffunction-sections -fdata-sections")
   ```

2. **Enable linker garbage collection**:
   ```cmake
   add_link_options(-Wl,--gc-sections)
   ```

3. **Reduce buffer sizes** (config.h):
   ```c
   #define LOG_BUFFER_SIZE 32768  /* Was 65536 */
   #define MISSION_MAX_WAYPOINTS 50  /* Was 100 */
   ```

4. **Check size breakdown**:
   ```bash
   arm-none-eabi-size -B build/ucav_fc_firmware.elf
   # Lists text, data, bss sections
   
   arm-none-eabi-nm -S --size-sort build/ucav_fc_firmware.elf | tail -20
   # Lists largest symbols
   ```

---

#### Problem: Linker errors (undefined reference)

**Error example**:
```
undefined reference to `ekf_predict'
collect2.exe: error: ld returned 1 exit status
```

**Cause**: Source file not included in CMakeLists.txt or wrong include path

**Solution**:

1. **Verify CMakeLists.txt source list**:
   ```cmake
   file(GLOB_RECURSE SOURCES "src/**/*.c")
   # OR explicitly list files:
   set(SOURCES
       src/flight_controller.c
       src/ekf_sensor_fusion.c
       # ... add missing files
   )
   ```

2. **Check header include paths**:
   ```cmake
   include_directories(${PROJECT_SOURCE_DIR}/src)
   include_directories(${PROJECT_SOURCE_DIR}/src/modules)
   include_directories(${PROJECT_SOURCE_DIR}/src/drivers)
   ```

3. **Rebuild clean**:
   ```bash
   rm -rf build
   mkdir build && cd build
   cmake ..
   make
   ```

---

#### Problem: Wrong compiler optimization causing EKF divergence

**Symptom**: Algorithm works in debug mode but fails with -O2/-O3

**Cause**: Floating-point rounding with aggressive optimization

**Solution** (CMakeLists.txt):
```cmake
# Set specific optimization per file
set_source_files_properties(src/modules/ekf/ekf_sensor_fusion.c
    PROPERTIES COMPILE_FLAGS "-O1"  # Keep EKF at -O1
)

# OR disable specific optimizations
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fno-associative-math -fno-fast-math")
```

---

### 2. Hardware & Deployment Issues

#### Problem: ST-Link not detected by OpenOCD/STM32CubeProgrammer

**Error example**:
```
Error: libusb_open() failed with LIBUSB_ERROR_ACCESS
Error: unable to get the access to the STM32 device
```

**Solutions**:

1. **Check USB connection**:
   ```bash
   lsusb | grep -i stm  # Linux
   system_profiler SPUSBDataType | grep STM  # macOS
   # Windows Device Manager: check if "STM32 STLink" appears
   ```

2. **Fix USB permissions** (Linux):
   ```bash
   sudo usermod -a -G dialout $USER
   # OR
   sudo chmod 666 /dev/bus/usb/*/
   ```

3. **Reinstall ST-Link drivers**:
   ```bash
   # macOS/Linux (libusb should be installed)
   sudo apt-get install libusb-1.0-0-dev
   
   # Windows: Download from ST website
   # https://www.st.com/en/development-tools/stlink-v3set.html
   ```

4. **Reset ST-Link**:
   ```bash
   # Disconnect from USB
   # Wait 5 seconds
   # Reconnect
   ```

---

#### Problem: Flash verification failed after programming

**Error example**:
```
Error: Verification failed at address 0x08000000
Expected: 0x48, Got: 0xFF
```

**Cause**: FLASH corrupted, verify process error, or incomplete erase

**Solutions**:

1. **Erase entire chip first**:
   ```bash
   openocd -f interface/stlink.cfg -f target/stm32h7x.cfg \
   -c init -c "reset init" -c "stm32h7x mass_erase 0" -c shutdown
   ```

2. **Verify with slower clock**:
   ```bash
   openocd -c "adapter speed 1000"  # 1 MHz instead of default 4 MHz
   ```

3. **Try different flashing tool**: Use STM32CubeProgrammer instead of OpenOCD

4. **Check for FLASH write protection**:
   ```bash
   STM32_Programmer_CLI -c port=SWD -ob displ
   # Look for "RDP" level
   ```

---

#### Problem: Board not responding (no heartbeat telemetry)

**Debugging steps**:

1. **Verify board power**:
   ```
   STM32H745 Power supply: 3.3V ±5%
   Check voltage with multimeter on VCC pin
   ```

2. **Check reset circuit**:
   ```
   NRST pin should rise to 3.3V within 1ms of power-up
   ```

3. **Verify SWDIO/SWDCLK connections**:
   ```
   PA13 (SWDIO)  - Check continuity to ST-Link pin 7
   PA14 (SWDCLK) - Check continuity to ST-Link pin 9
   GND           - Check continuity
   ```

4. **Read device memory**:
   ```bash
   openocd -f interface/stlink.cfg -f target/stm32h7x.cfg \
   -c init -c "dump_image /tmp/dump.bin 0x08000000 100" -c shutdown
   ```

5. **Check for stuck status LED**:
   - If always ON: possible short
   - If always OFF: possible power issue

---

### 3. Serial Communication Issues

#### Problem: No telemetry output on serial port

**Symptoms**: 
- Monitor.sh connects but no data appears
- MAVLink checksum errors
- Random garbage characters

**Diagnostics**:

1. **Verify serial port is correct**:
   ```bash
   ls -la /dev/ttyUSB*  # Linux
   ls -la /dev/cu.*     # macOS
   Mode COM3            # Windows CMD
   ```

2. **Check baud rate** (default: 57600):
   ```bash
   stty -F /dev/ttyUSB0 57600  # Linux
   ```

3. **Test with loopback** (without firmware):
   ```bash
   # Send test string, should receive same
   echo "TEST" > /dev/ttyUSB0
   cat /dev/ttyUSB0
   ```

4. **Monitor UART1 pins** (with oscilloscope):
   - PA9 (UART1 TX) - Should see pulses at startup
   - PA10 (UART1 RX) - Should see command pulses when GCS connects
   - GND - Reference

5. **Check UART configuration in flight_controller.c**:
   ```c
   // Verify UART1 is initialized
   // UART1 pins: PA9 (TX), PA10 (RX)
   // Baud rate: 57600
   // Data bits: 8, Stop bits: 1, Parity: None
   ```

**Common baud rate issues**:
| Observed | Cause | Fix |
|----------|-------|-----|
| Garbage characters | Wrong baud rate | Match config.h `MAVLINK_BAUD_RATE` |
| No output | UART disabled | Check HAL initialization in main.c |
| Intermittent | Clock mismatch | Verify HSE crystal frequency |

---

#### Problem: MAVLink checksum errors

**Error message** (in QGroundControl):
```
Received message with incorrect checksum (expected 0xAA, got 0xBB)
Msg ID XXX
```

**Cause**: Corrupted packet transmission or incorrect serialization

**Solutions**:

1. **Verify MAVLink message generation** (mavlink_handler.c):
   ```c
   // Check packet structure
   uint8_t msg[256];
   uint16_t len = mavlink_msg_heartbeat_pack(...);
   // Verify len > 0 and msg[0] == 0xFE (MAVLink v1 STX)
   ```

2. **Reduce UART baud rate** temporarily:
   ```c
   #define MAVLINK_BAUD_RATE 9600  /* Debug at slower speed */
   ```

3. **Check for UART FIFO overflow**:
   ```c
   // Monitor uart_errors counter
   // If increasing: UART DMA buffer too small
   #define UART_BUFFER_SIZE 2048  /* Increase if needed */
   ```

---

### 4. Sensor Issues

#### Problem: EKF divergence (covariance grows unbounded)

**Symptoms**:
- Position estimates drift rapidly
- Attitude angles grow unreasonably large
- Vehicle doesn't respond to corrections

**Root causes**:

1. **Sensor not initialized**:
   ```c
   // Check sensor_manager_read_imu() returns valid data
   // Verify IMU NOT_RESPONDING flag
   ```

2. **Inconsistent measurement updates**:
   ```c
   // Should happen every 5ms at 200 Hz
   // Check ekf_update_gnss() timing
   ```

3. **Too small measurement noise**:
   ```c
   #define EKF_MEAS_NOISE_COMPASS 45.0f  /* Increase if ±45° compass error */
   #define EKF_MEAS_NOISE_GNSS_POS 10.0f  /* Increase if noisy GPS */
   ```

**Debugging**:

```c
// Add telemetry dump in flight_controller.c
if (g_ekf.state_covariance[0][0] > 100.0f) {
    printf("WARNING: EKF covariance diverging: %.2f\n", g_ekf.state_covariance[0][0]);
    // Dump sensor readings
    printf("IMU: %.3f, %.3f, %.3f\n", g_imu_data.gx, g_imu_data.gy, g_imu_data.gz);
}
```

---

#### Problem: GPS fix not acquired

**Symptoms**:
- GPS fix status always 0 or 1 (not locked)
- Position jumps around after brief lock

**Solutions**:

1. **Wait for acquisition**:
   - First fix typically takes 30-60 seconds
   - Multipath environment extends time
   - Check number of satellites (need ≥5 for fix)

2. **Check antenna placement**:
   ```
   ✓ Clear sky view above antenna
   ✓ At least 1 meter from magnet compasses
   ✓ Not inside conductive enclosure
   ✗ Antenna mounted upside-down
   ✗ Covered by carbon fiber fuselage
   ```

3. **Verify GNSS serial connection**:
   ```bash
   # Connect USB-to-UART to GNSS TX/RX
   screen /dev/ttyUSB0 38400  # Check UBX protocol messages
   ```

4. **Check GNSS configuration** (config.h):
   ```c
   #define GNSS_UPDATE_RATE 10  /* Hz */
   #define GNSS_MIN_SATELLITES 5
   ```

---

#### Problem: Compass/magnetometer no heading lock

**Symptoms**:
- Yaw angle doesn't track vehicle rotation
- Heading jumps between mode flights

**Solutions**:

1. **Calibrate compass**:
   ```
   - Place aircraft on level surface
   - Rotate 360° in horizontal plane (minimum 2 rotations)
   - Minimum speed: 1 rotation per 30 seconds
   - Update calibration matrix in control station
   ```

2. **Check for magnetic interference**:
   ```
   - Keep compass ≥1 meter from motors
   - Keep compass ≥1 meter from power distribution board
   - Check for nearby metallic structures during flight
   ```

3. **Verify compass orientation**:
   ```c
   // In flight_controller.c initialization
   // Check COMPASS_ORIENTATION enum (0-24 defined orientations)
   // Default assumes: +X forward, +Y right, +Z down
   ```

---

### 5. Failsafe & Safety System

#### Problem: Unexpected mode change or RTH triggered

**Log messages**:
```
FAILSAFE: GPS_LOSS (no satellites for 3.0 seconds)
FAILSAFE: ATTITUDE_UNRECOVERABLE (roll 82.3°, pitch 58.1°)
```

**Debugging**:

1. **Check GPS loss timeout**:
   ```c
   #define GPS_LOSS_TIMEOUT 3.0f  /* seconds */
   // Increase if frequent false triggers in GPS-denied areas
   #define GPS_LOSS_TIMEOUT 5.0f
   ```

2. **Check attitude limits**:
   ```c
   #define MAX_ROLL 80.0f   /* degrees */
   #define MAX_PITCH 60.0f  /* degrees */
   // Increase if legitimate acrobatic flight attempted
   ```

3. **Verify failsafe action** is correct:
   ```c
   // In failsafe_manager.c
   if (failsafe_reason == FAILSAFE_GPS_LOSS) {
       flight_controller_set_mode(FLIGHT_MODE_RTH);  // Return to home
   }
   ```

---

#### Problem: Geofence boundary causes unintended termination

**Symptom**: Aircraft lands or returns unexpectedly

**Solution**:

1. **Check geofence configuration**:
   ```c
   #define GEOFENCE_ALT_MAX 200.0f  /* meters above launch */
   #define GEOFENCE_RADIUS 1000.0f  /* meters from launch point */
   #define GEOFENCE_ACTION GEOFENCE_ACTION_RTH  /* RTH, LOITER, or LAND */
   ```

2. **Reduce geofence size for testing**:
   ```c
   #define GEOFENCE_RADIUS 500.0f  /* Start small, expand after testing */
   ```

3. **Disable geofence temporarily**:
   ```c
   #define GEOFENCE_ENABLED 0  /* Resume after verification */
   ```

---

### 6. Motor & Actuator Issues

#### Problem: Motors not spinning or spinning weakly

**Diagnostics**:

1. **Check PWM output**:
   ```bash
   # With oscilloscope on motor PWM pins (PA5-PA8 or PB6-PB9)
   # Should see pulses at 400 Hz with varying duty cycle (1000-2000 µs)
   ```

2. **Verify ESC arm sequence**:
   ```c
   // in attitude_controller.c
   // PWM ramping: 1000 µs → 1500 µs over 2 seconds for arming
   // Then respond to throttle input
   ```

3. **Check motor mixer output**:
   ```bash
   # SITL output should show motor commands
   ./build/ucav_fc_sitl
   # Look for: Motor 1-4 PWM output in Hz
   ```

4. **Verify motor power supply**:
   - Battery voltage ≥3.7V per cell
   - Power connectors seated fully
   - No loose wires

---

#### Problem: Asymmetric motor thrust (vehicle drifts in level flight)

**Cause**: Trim calibration needed

**Solution**:

1. **Calibrate motor thrust scaling** (attitude_controller.c):
   ```c
   // Scale individual motor outputs
   #define MOTOR_1_SCALE 1.00f
   #define MOTOR_2_SCALE 0.98f  /* Slightly reduce if over-powerful */
   #define MOTOR_3_SCALE 1.00f
   #define MOTOR_4_SCALE 1.02f  /* Slightly increase if under-powered */
   ```

2. **Auto-leveling check**:
   ```c
   // In level flight at steady throttle
   // Roll/pitch PID should self-correct within ±2° in 1 second
   // If not: increase P gain gradually
   #define ATTITUDE_CONTROL_ANGLE_P 4.5f  /* Increase by 10% if sluggish */
   ```

---

### 7. Testing & Validation

#### Test Checklist Before First Flight

- [ ] **Code compiles without warnings**
  ```bash
  cd build && cmake .. && make 2>&1 | grep -i warning
  # Should output nothing or only style warnings
  ```

- [ ] **Firmware downloads to board**
  ```bash
  ./deploy.sh  # Verify "Firmware deployed successfully"
  ```

- [ ] **Serial telemetry visible**
  ```bash
  ./monitor.sh  # Look for "HEARTBEAT" messages every 1 second
  ```

- [ ] **All sensors report valid data**
  ```
  Expect in monitor output:
  - IMU status: OK
  - GPS status: OK (after fix acquired)
  - Compass status: OK
  - Barometer status: OK
  ```

- [ ] **EKF converges**
  ```
  Within 30 seconds, IMU, GPS, and compass should agree
  ```

- [ ] **Attitude control responds**
  ```bash
  # Issue RC commands via telemetry
  # Vehicle should respond within 200ms
  ```

- [ ] **Motor test**
  ```bash
  # Start with motors off ground in STABILIZE mode
  # Slowly increase throttle
  # All 4 motors should spin smoothly with no vibration
  ```

---

### 8. Advanced Debugging

#### Hardware-in-the-Loop (HIL) Testing

```bash
# Compile SITL simulator
cd build && cmake .. -DBUILD_SITL=ON && make

# Run with verbose logging
./ucav_fc_sitl --verbose --duration 300

# Expected output every 100ms:
# state: pos=[0.0, 0.0, -5.0] vel=[2.0, 0.0, 0.0]
# telemetry: heartbeat, attitude, position packets
```

#### Enable Debug Logging

Add to flight_controller.c:

```c
#define DEBUG_ENABLED 1

#if DEBUG_ENABLED
#define DEBUG_PRINT(fmt, ...) printf("[DEBUG] " fmt "\n", ##__VA_ARGS__)
#else
#define DEBUG_PRINT(fmt, ...)  // No-op in release
#endif

// Usage:
DEBUG_PRINT("EKF state: %.3f, %.3f, %.3f", 
    g_ekf.state.px, g_ekf.state.py, g_ekf.state.pz);
```

#### Profiling Execution Time

```c
// In main.c loop
#include <time.h>
uint32_t start_time = systick_get_ms();

flight_controller_update();

uint32_t elapsed = systick_get_ms() - start_time;
if (elapsed > 10) {
    printf("WARNING: Main loop took %u ms (>10 ms target)\n", elapsed);
}
```

---

## Reference Documentation

- **STM32H745 Reference Manual**: [Download from ST](https://www.st.com/resource/en/reference_manual/dm00176879-stm32h745-stm32h747-stm32h755-and-stm32h757-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf)

- **MAVLink Protocol**: [MAVLink Dev Guide](https://mavlink.io/en/)

- **OpenOCD Debugging**: [OpenOCD User Manual](http://openocd.org/doc/html/index.html)

- **ARM Cortex-M7**: [Technical Reference Manual](https://developer.arm.com/documentation/100166/0001)

---

## Emergency Contacts & Resources

- **ST Support Forum**: https://community.st.com
- **ARM Cortex Support**: https://developer.arm.com/support
- **OpenOCD Issues**: https://sourceforge.net/p/openocd/tickets/
- **UCAV Project Issues**: (Local issue tracker)

---

**Last Updated**: 2024
**Document Version**: 1.0
**Compatibility**: UCAV FC Firmware v1.0+, STM32H745 hardware
