# UCAV Flight Controller - Project Index & File Reference

## Quick Navigation

- **Getting Started**: [QUICK_START.md](QUICK_START.md) - 5-minute setup guide
- **Full Documentation**: [README.md](README.md) - Complete feature & build reference
- **Troubleshooting**: [TROUBLESHOOTING.md](TROUBLESHOOTING.md) - Debug guide & common issues
- **Design Specification**: `UCAV_FC_Design_Document.md` - 13-section engineering spec (up two directories)

---

## Project Structure

### Core Firmware (`src/`)

#### Flight Controller Core
- **flight_controller.h/c** (Primary autopilot orchestrator)
  - Main flight control loop (100 Hz + 400 Hz scheduling)
  - 10 system states (DISARMED, PRE_FLIGHT, ARMED, FLYING, FAILSAFE, LANDED, etc.)
  - Command interfaces: `flight_controller_set_mode()`, `flight_controller_set_armed()`
  - Sensor fusion orchestration: calls EKF, control, navigation subsystems in sequence
  - Status telemetry aggregation

#### Hardware Abstraction Layer (`drivers/`)
- **sensor_manager.h/c** (Unified sensor interface)
  - Triple IMU redundancy & voting (BMI088, ICM-42670, LSM6DSM)
  - Dual compass failover (HMC5983, RM3100)
  - Dual barometer consensus (MS5607, BMP388)
  - Dual GNSS with automatic switchover (u-blox F9P primary, M8 secondary)
  - Motor output mixing (PWM or DShot)
  - Sensor stubs with `TODO` comments for HAL implementation

#### Sensor Fusion (`modules/ekf/`)
- **ekf_sensor_fusion.h/c** (Extended Kalman Filter, 200 Hz)
  - 23-state vector: [px, py, pz, vx, vy, vz, q0-q3, bax, bay, baz, bgx, bgy, bgz, mz]
  - Prediction: dead-reckoning + quaternion kinematics
  - Updates: compass heading, barometer altitude, GNSS pos/vel, airspeed, optical flow
  - Quaternion library: normalization, axis-angle, Euler extraction
  - Matrix utilities: multiplication, transpose, determinant

#### Attitude Control (`modules/control/`)
- **attitude_controller.h/c** (400 Hz cascaded PID)
  - Outer loop: Attitude angle → rate command (3 DOF)
  - Inner loop: Angular rate → motor command (3 DOF)
  - Anti-windup integral saturation
  - Motor mixer: Quad-X configuration (4-motor rotor mapping)
  - PWM output: 1000-2000 µs servo format

- **position_controller.h/c** (100 Hz outer loop)
  - Position error calculation
  - Velocity command generation
  - Altitude/throttle control
  - Attitude reference computation from velocity errors

#### Autonomous Navigation (`modules/navigator/`)
- **autopilot.h/c** (Waypoint navigation & mission planning)
  - Waypoint sequencing (up to 100 points)
  - Haversine distance calculation
  - Bearing computation for heading guidance
  - Acceptance radius logic (default 20m)
  - Mission state machine (HOME, WAYPOINT_N, LOITERING, LANDING)

#### Safety Management (`modules/safety/`)
- **failsafe_manager.h/c** (Autonomous emergency handling)
  - GPS loss detection (3-second timeout)
  - Attitude unrecoverable (roll >80°, pitch >60°)
  - IMU failure detection (motion stasis timeout)
  - Battery voltage monitoring
  - Geofence boundary enforcement
  - Failsafe actions: RTH, LOITER, LAND, TERMINATE

#### Communications (`modules/comms/`)
- **mavlink_handler.h/c** (MAVLink v1.0 protocol)
  - HEARTBEAT: system status, arm state, mode
  - ATTITUDE: roll/pitch/yaw, angular rates
  - POSITION: lat/lon/altitude
  - GPS_RAW_INT: GNSS fix status
  - STATUSTEXT: human-readable alerts
  - Packet serialization (uint8, uint16, float, double writers)
  - GCS integration ready (QGroundControl, Mission Planner, etc.)

#### Common Definitions
- **common_types.h** (311 lines of data structures)
  - Vector/matrix types: `vector3_t`, `matrix3_t`
  - Quaternion: `quaternion_t`
  - Sensor data: IMU, GNSS, compass, barometer, airspeed, optical flow
  - State vectors: attitude, position, velocity
  - Flight modes: MANUAL, STABILIZE, AUTO, LOITER, RTH, LAND, FAILSAFE
  - System enums: arm state, GPS fix type, failsafe reason
  - Parameters struct (200+ tuning gains)

#### Platform Entry Points
- **main.c** (Bare metal scheduler)
  - 1 kHz SysTick ISR with task flags
  - Task scheduling (400 Hz, 100 Hz, 10 Hz, 1 Hz rates)
  - Pre-flight checks (sensor validation)
  - Infinite main loop with preflight blocking

- **startup.c** (ARM boot sequence)
  - Vector table construction
  - Exception handlers (Hard Fault, Usage Fault, Memory Manage)
  - Data section copy (FLASH → DTCM at startup)
  - BSS zeroing
  - FPU (floating-point) initialization pre-main()

---

### Build System

#### CMake Configuration
- **CMakeLists.txt** (Master build script, 125 lines)
  - Cross-compiler setup: `arm-none-eabi-gcc`
  - STM32H745 specific flags: `-mcpu=cortex-m7 -mfpu=fpv5-sp-d16`
  - Optimization: `-O2` for production, `-g` for debug
  - Optional targets: SITL build, unit test build
  - Output artifacts: `.elf` (debug), `.bin` (flash), `.dis` (disassembly)
  - Linker script inclusion: `stm32h745.ld`
  - Size reporting post-build

- **config/stm32h745.cmake** (Board configuration, 22 lines)
  - MCU_MODEL: STM32H745XIK
  - FLASH: 2 MB @ 0x08000000
  - RAM: 1 MB (DTCM, SRAM1, SRAM2)
  - Compiler defines: STM32H745xx, USE_HAL_DRIVER, FPU_PRESENT
  - Floating-point ABI: hard (hardware acceleration)
  - Optimization level: -O3 for release, -O0 for debug

- **config/stm32h745.ld** (Linker script, 140 lines)
  - Memory sections: FLASH (code), DTCM (fast data), SRAM1/2/3 (general RAM)
  - Vector table: first section in FLASH
  - Initialized data (.data): copied from FLASH to DTCM at boot
  - Uninitialized data (.bss): zeroed in DTCM
  - Heap: 64 KB in SRAM1
  - Stack: 16 KB in SRAM1 (grows downward)
  - Symbol definitions for C code (__stack_top, _sidata, etc.)

- **config/config.h** (Tuning parameters, 250 lines)
  - Control rates: 400 Hz (attitude), 100 Hz (main), 10 Hz (comms), 1 Hz (slow)
  - EKF settings: process/measurement noise
  - PID gains: attitude angle & rate control
  - Navigation: waypoint radius, speed limits, loiter radius
  - Safety: failsafe timeouts, angle limits, battery thresholds
  - Sensor ranges: altitude, temperature, airspeed
  - Memory: buffer sizes, mission waypoint count

---

### Testing & Simulation

#### Simulation (`test/`)
- **sitl_main.c** (Software-in-the-loop, 200 lines)
  - Physics engine: NED position/velocity/attitude/angular rates
  - Double-integrator dynamics with ground collision
  - Synthetic sensor generation: IMU + GNSS with noise injection
  - 1 kHz simulation loop (real-time capable)
  - MAVLink telemetry output every 100ms
  - 100-second default mission (configurable)
  - Builds for x86-64 (Linux/macOS/Windows) with `-DBUILD_SITL=ON`

#### Unit Tests
- **test_ekf.c** (Algorithm validation, 120 lines)
  - test_ekf_initialization(): Verifies startup state
  - test_ekf_predict(): 1000 integration steps, state dump
  - test_ekf_compass_update(): Heading fusion verification
  - test_attitude_controller(): PID gain loading, rate command generation
  - test_motor_mixer(): PWM output saturation testing
  - PASS/FAIL reporting with verbose output

---

### Build Scripts & Utilities

#### Linux/macOS
- **build.sh** (Bash build wrapper, 90 lines)
  - Prerequisite checking (arm-none-eabi-gcc, cmake)
  - Configurable target board (stm32h745, pixhawk5)
  - Configurable build type (Release, Debug)
  - Parallel job control
  - Color-coded output (✓ success, ✗ error)
  - Artifact listing (ELF size, BIN size)

#### Windows
- **build.bat** (Batch build wrapper, 100 lines)
  - Same functionality as build.sh for Windows CMD
  - Prerequisite checking adapted for Windows
  - Color-coded output using Windows ANSI codes

#### Hardware Deployment
- **deploy.sh** (Flashing & deployment, 150 lines)
  - Menu-driven deployment method selection
  - STM32CubeProgrammer: Recommended, most reliable
  - OpenOCD: Open-source, scriptable
  - J-Link: Commercial, high-speed option
  - Manual instructions for ST-Link Utility
  - Firmware info display (size, entry point)
  - Serial connection guidelines

#### Serial Monitoring
- **monitor.sh** (Serial monitor wrapper, 50 lines)
  - Auto-detect serial port (/dev/ttyUSB0, /dev/ttyACM0, etc.)
  - Tool priority: screen > minicom > picocom
  - Configurable baud rate (default 57600)
  - Usage: `./monitor.sh` or `./monitor.sh /dev/ttyUSB0`

#### Device Configuration
- **openocd_stm32h745.cfg** (OpenOCD config, 20 lines)
  - Configures ST-Link interface for STM32H7x
  - Adapter speed: 4000 kHz (configurable)
  - Initialization commands for debugging

---

### Documentation

- **README.md** (350+ lines)
  - Project overview & feature summary
  - Hardware target specifications
  - Build instructions (Linux, macOS, Windows)
  - Flashing procedures (3 methods)
  - Configuration file format
  - Flight mode definitions (8 modes)
  - Testing workflow (6 phases: SITL → HIL → Free flight)
  - Performance specifications
  - Troubleshooting quick reference

- **QUICK_START.md** (This file)
  - 5-minute setup guide
  - Folder structure overview
  - Key files to edit for tuning
  - Testing workflow (6 phases)
  - Common configuration tasks
  - Performance benchmarks
  - Debugging tips
  - Serial communication reference
  - Emergency recovery procedures

- **TROUBLESHOOTING.md** (1200+ lines, comprehensive)
  - Quick reference table (build/deploy/runtime issues)
  - Detailed sections:
    1. Build system troubleshooting (overflow, linker errors, optimization issues)
    2. Hardware & deployment (ST-Link detection, FLASH verification, power)
    3. Serial communication (no telemetry, MAVLink errors, baud rate issues)
    4. Sensor issues (EKF divergence, GPS lock, compass heading)
    5. Failsafe & safety (GPS loss, attitude limits, geofence)
    6. Motor & actuators (no spin, asymmetric thrust, trim calibration)
    7. Testing & validation (pre-flight checklist, HIL setup)
    8. Advanced debugging (profiling, logging, register analysis)

- **DESIGN_DOCUMENT.md** (15,000+ lines, reference only)
  - 13 sections: System Overview, Hardware, Sensors, Software, Autonomy, GCS, Safety, PCB, Stack, Integration, Testing, Production, BOM
  - Reference architecture (not recompiled in this project)

---

## Code Size & Footprint

| Component | Lines of Code | Flash (est.) | RAM (est.) |
|-----------|--------------|--------------|-----------|
| flight_controller.c | 300 | 12 KB | 2 KB |
| sensor_manager.c | 400 | 18 KB | 4 KB |
| ekf_sensor_fusion.c | 500 | 22 KB | 6 KB |
| attitude_controller.c | 250 | 11 KB | 2 KB |
| position_controller.c | 200 | 9 KB | 1 KB |
| autopilot.c | 150 | 7 KB | 1 KB |
| failsafe_manager.c | 200 | 9 KB | 2 KB |
| mavlink_handler.c | 180 | 8 KB | 1 KB |
| main.c + startup.c | 100 | 5 KB | 1 KB |
| **Firmware Total** | **2,280** | **~101 KB** | **~20 KB** |
| **Overhead** (BSS, heap, stack) | — | — | **~82 KB** |
| **Total Used** | — | **~101 KB / 2048 KB (4.9%)** | **~102 KB / 1024 KB (10%)** |

---

## Dependency Graph

```
main.c
  └─ flight_controller.c
      ├─ sensor_manager.c (drivers)
      │   ├─ IMU (BMI088, ICM-42670, LSM6DSM)
      │   ├─ Compass (HMC5983, RM3100)
      │   ├─ Barometer (MS5607, BMP388)
      │   ├─ GNSS (u-blox F9P, M8)
      │   └─ Airspeed (DLHR)
      ├─ ekf_sensor_fusion.c (modules/ekf)
      │   └─ common_types.h
      ├─ attitude_controller.c (modules/control)
      │   └─ common_types.h
      ├─ position_controller.c (modules/control)
      │   └─ common_types.h
      ├─ autopilot.c (modules/navigator)
      │   └─ common_types.h
      ├─ failsafe_manager.c (modules/safety)
      │   └─ common_types.h
      └─ mavlink_handler.c (modules/comms)
          └─ common_types.h
```

---

## How to Use This Index

1. **First Time?** → Read [QUICK_START.md](QUICK_START.md) (this doc)
2. **Building Questions?** → Check [CMakeLists.txt](CMakeLists.txt) build options
3. **Tuning Flight Controller?** → Edit [config/config.h](config/config.h)
4. **Sensor Not Working?** → Check [src/drivers/sensor_manager.c](src/drivers/sensor_manager.c)
5. **Algorithm Issues?** → See [src/modules/ekf/ekf_sensor_fusion.c](src/modules/ekf/ekf_sensor_fusion.c)
6. **Deployment Problem?** → Run [deploy.sh](deploy.sh)
7. **Serial Issues?** → Use [monitor.sh](monitor.sh)
8. **Stuck?** → Read [TROUBLESHOOTING.md](TROUBLESHOOTING.md)
9. **Full Details?** → See [README.md](README.md)
10. **Architectural Overview?** → Reference [UCAV_FC_Design_Document.md](../UCAV_FC_Design_Document.md)

---

## File Modification Cheat Sheet

| Goal | File to Edit | Section |
|------|--------------|---------|
| Increase control loop rate | `main.c` | SysTick ISR frequency |
| Tune PID gains | `config/config.h` | ATTITUDE_CONTROL_* defines |
| Add waypoint | `src/modules/navigator/autopilot.c` | mission_t struct |
| Change failsafe action | `config/config.h` | GEOFENCE_ACTION |
| Adjust sensor noise | `config/config.h` | EKF_MEAS_NOISE_* |
| Change motor count | `src/modules/control/attitude_controller.c` | MOTOR_MIXER_TYPE |
| Modify UART baud | `config/config.h` | MAVLINK_BAUD_RATE |
| Increase buffer size | `config/config.h` | LOG_BUFFER_SIZE, MISSION_MAX_WAYPOINTS |
| Enable SITL simulation | `build.sh` | `-DBUILD_SITL=ON` |
| Add debug logging | `src/flight_controller.c` | printf() statements |

---

## Performance Profiling

### Expected Execution Times
| Component | Rate | Period | Typical Duration |
|-----------|------|--------|------------------|
| SysTick ISR | 1 kHz | 1 ms | <100 µs |
| IMU read | 1 kHz (async) | 1 ms | ~50 µs per sample |
| EKF predict | 200 Hz | 5 ms | ~2 ms (matrix ops) |
| Attitude control | 400 Hz | 2.5 ms | ~1 ms (PID cascada) |
| Position control | 100 Hz | 10 ms | ~1 ms (outer loop) |
| MAVLink encode | 10 Hz | 100 ms | ~0.5 ms per packet |
| Total slack | — | — | ~3-4 ms / 10 ms main cycle |

---

## Continuous Integration / Build Validation

### Pre-Commit Checklist
```bash
./build.sh stm32h745 Release  # Should complete in <30 seconds
arm-none-eabi-size build/ucav_fc_firmware.elf  # Should show text < 1.5 MB
```

### Pre-Flight Checklist
```bash
./deploy.sh                   # Flash successful
./monitor.sh                  # See HEARTBEAT every second
screen -S calibrate          # Hold in level flight, all sensors agree
```

---

## Glossary & Quick Reference

| Acronym | Meaning | File |
|---------|---------|------|
| EKF | Extended Kalman Filter | ekf_sensor_fusion.c |
| HAL | Hardware Abstraction Layer | sensor_manager.c |
| MAVLink | Micro Aerial Vehicle Link | mavlink_handler.c |
| SITL | Software-in-the-Loop | sitl_main.c |
| HIL | Hardware-in-the-Loop | deploy.sh (planning) |
| RTH | Return to Home | autopilot.c, failsafe_manager.c |
| NED | North-East-Down coordinates | common_types.h |
| GCS | Ground Control Station | mavlink_handler.c |
| PWM | Pulse Width Modulation | attitude_controller.c |
| PID | Proportional-Integral-Derivative | attitude_controller.c |
| INS | Inertial Navigation System | ekf_sensor_fusion.c |
| IMU | Inertial Measurement Unit | sensor_manager.c |
| GNSS | Global Navigation Satellite System | sensor_manager.c |

---

**Last Updated**: 2024  
**Version**: 1.0  
**Maintained By**: UCAV Flight Systems Team

