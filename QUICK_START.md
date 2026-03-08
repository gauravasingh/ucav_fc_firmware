# UCAV Flight Controller - Quick Start Guide

## 5-Minute Setup (Linux/macOS)

### 1. Install Dependencies
```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install build-essential git cmake
sudo apt-get install arm-none-eabi-gcc arm-none-eabi-g++ arm-none-eabi-binutils
sudo apt-get install openocd screen

# macOS
brew install cmake arm-none-eabi-gcc openocd
```

### 2. Build Firmware
```bash
cd ucav_fc_firmware
./build.sh          # Build for hardware (STM32H745)
# OR
cd build && cmake .. -DBUILD_SITL=ON && make
./build/ucav_fc_sitl  # Run software simulator
```

### 3. Flash to Hardware
```bash
# Connect ST-Link to STM32H745 (SWDIO on PA13, SWDCLK on PA14)
./deploy.sh
# Select option 1 (STM32CubeProgrammer) or 2 (OpenOCD)
```

### 4. Monitor Output
```bash
./monitor.sh
# Expect: HEARTBEAT messages every 1 second
```

---

## Folder Structure

```
ucav_fc_firmware/
├── src/                          # Firmware source code
│   ├── flight_controller.c        # Main autopilot orchestrator
│   ├── main.c                     # Entry point and task scheduler
│   ├── startup.c                  # ARM boot code
│   ├── common_types.h             # Shared data structures
│   ├── drivers/
│   │   └── sensor_manager.c       # Hardware abstraction layer
│   └── modules/
│       ├── ekf/                   # Extended Kalman Filter
│       ├── control/               # Attitude & position control
│       ├── navigator/             # Autopilot/waypoint navigation
│       ├── safety/                # Failsafe management
│       └── comms/                 # MAVLink communication
├── config/
│   ├── config.h                   # Flight tuning parameters
│   ├── stm32h745.cmake           # Board-specific settings
│   └── stm32h745.ld              # Memory layout (linker script)
├── test/
│   ├── test_ekf.c                # Unit tests (EKF, control, motors)
│   └── sitl_main.c               # Software simulator
├── build/                         # Compiled artifacts (auto-generated)
│   ├── ucav_fc_firmware.elf      # Executable for debugging
│   ├── ucav_fc_firmware.bin      # Binary for flashing
│   ├── ucav_fc_firmware.dis      # Disassembly for analysis
│   └── ...
├── CMakeLists.txt                 # Build system configuration
├── build.sh                       # Bash build script
├── build.bat                      # Windows batch build script
├── deploy.sh                      # Firmware flashing script
├── monitor.sh                     # Serial monitor script
├── openocd_stm32h745.cfg         # OpenOCD debugger config
├── README.md                      # Full documentation
├── TROUBLESHOOTING.md            # Detailed debugging guide
└── QUICK_START.md                # This file
```

---

## Build Options

### Target Boards
```bash
./build.sh stm32h745               # Default: STM32H745 (2-core)
./build.sh pixhawk5                # Pixhawk v5 (STM32H7 compatible)
```

### Build Types
```bash
./build.sh stm32h745 Release       # Optimized (-O3)
./build.sh stm32h745 Debug         # Debug symbols (-g)
```

### Number of Parallel Jobs
```bash
./build.sh stm32h745 Release 8     # Use 8 CPU cores
```

### Special Builds
```bash
# Software-in-the-loop simulator (runs on desktop PC)
cd build && cmake .. -DBUILD_SITL=ON && make

# Unit tests only
cd build && cmake .. -DBUILD_TESTS=ON && make
./test_ekf
```

---

## Key Files to Edit

### Tuning Flight Parameters
**File**: `config/config.h`

```c
// Attitude control gains (PID)
#define ATTITUDE_CONTROL_ANGLE_P 4.5f   // Increase if sluggish
#define ATTITUDE_CONTROL_ANGLE_I 0.05f  // Increase for altitude hold
#define ATTITUDE_CONTROL_ANGLE_D 0.3f   // Increase if oscillating

// Position control
#define WPNAV_ACCEPTANCE_RADIUS 20.0f   // Waypoint acceptance distance
#define VELOCITY_MAX 20.0f               // Maximum airspeed

// Safety thresholds
#define MAX_ROLL 45.0f                   // Max roll angle
#define GPS_LOSS_TIMEOUT 3.0f            // RTH trigger time
```

### Sensor Configuration
**File**: `src/drivers/sensor_manager.c`

```c
// Triple IMU voting
#define IMU_COUNT 3
#define IMU_AGREEMENT_THRESHOLD 0.1f  // Tolerance for IMU consensus

// GPS configuration
#define GNSS_MIN_SATELLITES 5          // Min satellites for fix
#define GNSS_UPDATE_RATE 10            // Hz
```

### EKF Tuning
**File**: `src/modules/ekf/ekf_sensor_fusion.c`

```c
// Measurement noise (smaller = trust sensor more)
#define EKF_MEAS_NOISE_GNSS_POS 5.0f   // Increase if GPS noisy
#define EKF_MEAS_NOISE_COMPASS 5.0f    // Increase if compass drifts
#define EKF_MEAS_NOISE_BAROMETER 2.0f  // Increase if pressure sensor noisy
```

---

## Testing Workflow

### Phase 1: SITL Simulation (No Hardware)
```bash
cd build
cmake .. -DBUILD_SITL=ON
make
./ucav_fc_sitl
# Runs 100-second virtual flight with synthetic sensors
# No hardware required
```

### Phase 2: Unit Tests
```bash
cd build
cmake .. -DBUILD_TESTS=ON
make
./test_ekf
# Tests EKF, attitude control, and motor mixer
# ~1-2 second runtime
```

### Phase 3: Hardware Connect (No Flight)
```bash
./deploy.sh                # Flash firmware
./monitor.sh               # Watch serial output
# Check for IMU/GPS/Compass initialization
# Verify telemetry every 100ms
```

### Phase 4: Captive Flight (Tethered)
```
1. Place aircraft on ground, tethered or on test stand
2. Connect RC transmitter (or telemetry link for computer commands)
3. Set to STABILIZE mode
4. Pulse throttle while holding level (no takeoff)
5. Verify motors respond within 200ms
6. Check gyro readings match pitch/roll inputs
```

### Phase 5: Free Flight (Manual)
```
1. Complete captive flight testing
2. Move to open area (safety perimeter marked)
3. Manual takeoff in STABILIZE mode
4. Verify altitude hold works (throttle neutral should maintain altitude)
5. Test gentle turns (should auto-level)
6. Practice landing
```

### Phase 6: Autonomous
```
1. Load mission via ground control station (QGroundControl)
2. Set to AUTO mode
3. Arm and command takeoff
4. Monitor GPS lock and waypoint progression
5. Issue RTH command
```

---

## Common Tasks

### Change Baud Rate
**File**: `config/config.h`
```c
#define MAVLINK_BAUD_RATE 57600   // Change to 9600 for slower comms
```

### Add New Waypoint
**File**: `src/modules/navigator/autopilot.c`
```c
mission_t mission = {
    .num_waypoints = 3,
    .waypoints = {
        {.lat = -35.3632, .lon = 149.1652, .alt = 100.0},  // Sydney
        {.lat = -35.3610, .lon = 149.1700, .alt = 150.0},  // Offset 500m
        {.lat = -35.3632, .lon = 149.1652, .alt = 50.0},   // Return to start
    }
};
```

### Adjust Failsafe Behavior
**File**: `config/config.h`
```c
#define GPS_LOSS_TIMEOUT 5.0f           // More tolerant to GPS dropouts
#define GEOFENCE_RADIUS 2000.0f         // Larger operating area
#define GEOFENCE_ACTION GEOFENCE_ACTION_RTH  // Return home on violation
```

### Modify Motor Configuration
**File**: `src/modules/control/attitude_controller.c`
```c
// For hexacopter instead of quadrotor:
#define MOTOR_MIXER_TYPE HEXA_X   // Change from QUAD_X
#define MOTOR_COUNT 6             // Update motor count
```

---

## Performance Benchmarks

| Component | Target Rate | Memory | Notes |
|-----------|------------|--------|-------|
| IMU sampling | 1000 Hz | 2 KB buffer | Triple redundancy |
| EKF sensor fusion | 200 Hz | 8 KB state + covariance | 23-state vector |
| Attitude control | 400 Hz | 4 KB | Cascaded PID (inner rate loop) |
| Position control | 100 Hz | 2 KB | Outer loop velocity command |
| Autopilot navigation | 10 Hz | 1 KB | Waypoint sequencing |
| Telemetry/comms | 10 Hz | 512 B buffer | MAVLink packets |
| **Total RAM** | — | ~50 KB used of 1 MB available | ~5% utilization |

---

## Debugging Tips

### Check Compiler Version
```bash
arm-none-eabi-gcc --version
# Expected: arm-none-eabi-gcc 9.3.1 or newer
```

### Verify Build Output
```bash
arm-none-eabi-size -B build/ucav_fc_firmware.elf
# Should show: text=XXX data=XXX bss=XXX
# Text should be <1.5 MB for optimal performance
```

### Monitor Firmware Size Trends
```bash
# After each build, compare:
ls -lh build/ucav_fc_firmware.elf
# Size growth indicates code creep
```

### Enable Verbose Build Output
```bash
cd build && make VERBOSE=1
# Shows full compiler commands (diagnose linker errors)
```

### Check for Floating-Point Issues
```c
// Add to flight_controller.c
#pragma GCC push_options
#pragma GCC optimize("O1")  // Reduce optimization for this function
void ekf_update() {
    // ... EKF code ...
}
#pragma GCC pop_options
```

---

## Serial Communication

### Default Configuration
- **Baud Rate**: 57600
- **Data Bits**: 8
- **Stop Bits**: 1
- **Parity**: None
- **Flow Control**: None (hardware default)

### Connect with Different Tools
```bash
# screen (most common)
screen /dev/ttyUSB0 57600

# minicom
minicom -b 57600 -D /dev/ttyUSB0

# picocom
picocom -b 57600 /dev/ttyUSB0

# Python
python3
>>> import serial
>>> ser = serial.Serial('/dev/ttyUSB0', 57600)
>>> print(ser.readline())
```

### Multi-Platform Notes
| OS | Port | Command |
|----|------|---------|
| Linux | `/dev/ttyUSB0` or `/dev/ttyACM0` | `screen /dev/ttyUSB0 57600` |
| macOS | `/dev/cu.usbserial-XXXXX` | `screen /dev/cu.usbserial-XXXXX 57600` |
| Windows | `COM3` or `COM4` | Use PuTTY or TeraTerm |

---

## Emergency Recovery

### Recovered Bricked STM32H745
If the bootloader is corrupted:

```bash
# Use STM32CubeProgrammer in system bootloader mode
# 1. Hold BOOT0 pin HIGH (3.3V)
# 2. Press NRST (reset) button
# 3. Release NRST, then release BOOT0
# 4. Device now boots to ROM bootloader (not user code)
# 5. STM32CubeProgrammer can reflash via UART or USB

STM32_Programmer_CLI -c port=COM3 -e all
STM32_Programmer_CLI -c port=COM3 -d ucav_fc_firmware.bin 0x08000000
```

### Rollback to Previous Firmware
```bash
# Keep backup of working binary
cp build/ucav_fc_firmware.bin build/ucav_fc_firmware_v1.0_backup.bin

# Restore if new version has issues
./deploy.sh
# Select firmware: build/ucav_fc_firmware_v1.0_backup.bin
```

---

## Next Steps

1. **Read Full Documentation**: `README.md`
2. **Study Design Document**: `UCAV_FC_Design_Document.md`
3. **Review Troubleshooting**: `TROUBLESHOOTING.md`
4. **Check API Reference**: Inline code comments in `src/`
5. **Run SITL Simulator**: `./build/ucav_fc_sitl`
6. **Execute Unit Tests**: `./build/test_ekf`
7. **Build for Hardware**: `./build.sh`
8. **Flash and Test**: `./deploy.sh` + `./monitor.sh`

---

## Support Resources

- **Design Document**: `UCAV_FC_Design_Document.md` (13 sections, 15K lines)
- **API Documentation**: In-code comments and function headers
- **Hardware Schematics**: Contact hardware team
- **FirmwareRepository**: `d:\LLM_projects\UCAV FC\ucav_fc_firmware`

---

**Version**: 1.0  
**LastUpdated**: 2024  
**Firmware Compatibility**: STM32H745 HAL v1.0+

---

### Keyboard Shortcuts (screen monitor)

| Key | Action |
|-----|--------|
| `Ctrl-A` then `D` | Detach (leave monitor running) |
| `Ctrl-A` then `R` | Reattach to detached session |
| `Ctrl-C` | Exit monitoring |
| `Ctrl-A` then `L` | Toggle logging to `screenlog.0` |
