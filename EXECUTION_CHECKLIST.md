# UCAV Flight Controller - Developer Execution Checklist

## Pre-Build Checklist

### Environment Setup
- [ ] **Toolchain installed**: `arm-none-eabi-gcc --version` shows v9.3+
- [ ] **CMake installed**: `cmake --version` shows v3.10+
- [ ] **Build tools present**: `gcc`, `g++`, `make` available
- [ ] **Git configured** (optional): `git config --global user.name`
- [ ] **Workspace writable**: Can create files in `d:\LLM_projects\UCAV FC\ucav_fc_firmware\`

### Repository Setup
- [ ] **Clone/extract project**: Files present in workspace
- [ ] **Directory structure correct**: `src/`, `config/`, `test/`, `build/` folders exist
- [ ] **Source files readable**: No permission errors on .h and .c files
- [ ] **CMakeLists.txt present**: `CMakeLists.txt` in project root
- [ ] **No stale build artifacts**: Pre-existing `build/` folder cleaned

### Documentation Review
- [ ] **Read QUICK_START.md**: Understand 5-minute setup
- [ ] **Review config/config.h**: Understand tuning parameters
- [ ] **Check sensor pinouts**: Verify I2C/SPI/UART connections
- [ ] **Scan README.md**: Know build commands and flight modes

---

## Build Verification Checklist

### Baseline Build (Production)
```bash
./build.sh stm32h745 Release
```

- [ ] **No compilation errors**: Build completes without ERROR messages
- [ ] **No warnings**: Output clean (or style warnings only)
- [ ] **Artifacts generated**:
  - [ ] `build/ucav_fc_firmware.elf` exists and >100 KB
  - [ ] `build/ucav_fc_firmware.bin` exists and >50 KB
  - [ ] `build/ucav_fc_firmware.dis` exists (disassembly)
- [ ] **Memory report acceptable**: Text <1.5 MB, BSS <100 KB
- [ ] **Build time reasonable**: <30 seconds on modern PC

### Debug Build
```bash
./build.sh stm32h745 Debug
```

- [ ] **Debug version compiles**: No -O3 optimization
- [ ] **Debug symbols present**: `readelf -S` shows .debug sections
- [ ] **Binary larger than Release**: Expected 20-30% larger
- [ ] **GDB compatibility**: Ready for debugger attachment

### SITL Simulator Build
```bash
cd build && cmake .. -DBUILD_SITL=ON && make
```

- [ ] **SITL executable created**: `build/ucav_fc_sitl` present
- [ ] **Runs on native platform**: Executes without ARM hardware
- [ ] **Generates telemetry**: Outputs attitude/position/velocity
- [ ] **Simulation convergent**: No numerical divergence after 100 seconds

### Unit Test Build
```bash
cd build && cmake .. -DBUILD_TESTS=ON && make
```

- [ ] **Test executable created**: `build/test_ekf` present
- [ ] **All tests pass**: Output shows "PASS" for 5 test cases
- [ ] **Execution fast**: Completes in <5 seconds
- [ ] **Test coverage adequate**: Tests EKF, attitude control, motor mixer

---

## Pre-Deployment Checklist

### Hardware Preparation
- [ ] **STM32H745 board powered**: 3.3V supply stable (measure with multimeter)
- [ ] **ST-Link debugger connected**: USB powered and recognized by OS
- [ ] **SWDIO/SWDCLK connected**: PA13/PA14 lines connected to ST-Link
- [ ] **GND reference**: Common ground between board and programmer
- [ ] **No shorts**: Visual inspection for solder bridges
- [ ] **Crystal oscillator** (HSE): If used, verify frequency markings

### Software Preparation
- [ ] **Firmware binary ready**: `build/ucav_fc_firmware.bin` recent (matches .elf mtime)
- [ ] **Deployment script reviewed**: Understand `deploy.sh` options
- [ ] **Backup created**: Copy of known-good firmware saved
- [ ] **Device list known**: Device ID (STM32H745XIK) confirmed in datasheet
- [ ] **OpenOCD config ready**: `openocd_stm32h745.cfg` customized if needed

### Communication Setup
- [ ] **Serial cable connected**: USB-to-UART or ST-Link UART TX/RX
- [ ] **Baud rate configured**: Terminal set to 57,600
- [ ] **Monitor script tested**: `./monitor.sh` can auto-detect port
- [ ] **Ground station ready**: QGroundControl or Mission Planner installed (optional)

---

## Deployment Execution Checklist

### Flashing Firmware
```bash
./deploy.sh
```

**Menu Selection**:
- [ ] **Option 1 (STM32CubeProgrammer) selected** - Most reliable
  - [ ] **Connection prompt**: "Connecting to STM32H745..."
  - [ ] **Erase prompt**: "Erasing Flash memory..."
  - [ ] **Program prompt**: "Programming Flash with firmware..."
  - [ ] **Verify prompt**: "Verifying Flash..."
  - [ ] **Success message**: "Firmware deployed successfully!"
  - [ ] **Reset complete**: "Resetting device..." shown

OR

- [ ] **Option 2 (OpenOCD) selected**
  - [ ] **Config loaded**: `openocd_stm32h745.cfg` found
  - [ ] **Adapter connected**: "Adapter Speed" message
  - [ ] **Target detected**: "target state: halted" shown
  - [ ] **Programming started**: "programming file" message
  - [ ] **Flash success**: "verified OK" shown

### Post-Flash Verification
- [ ] **No error messages**: Exit code = 0
- [ ] **Board responsive**: Device still powered (LED lit if present)
- [ ] **No smoke/fire**: Visual check for damage

---

## Serial Communication Verification Checklist

### Monitor Startup
```bash
./monitor.sh
```

- [ ] **Port detected**: Serial port `/dev/ttyUSB0` (Linux) or `COM3` (Windows) found
- [ ] **Connection established**: No "Permission denied" errors
- [ ] **Terminal responsive**: Can see keystrokes echoed back

### Firmware Initialization Output (First 2 Seconds)

**Expected messages**:
```
[BOOT] STM32H745 Bootloader
[INIT] Flight Controller v1.0
[INIT] Sensors Initializing...
[INIT] IMU 1: OK
[INIT] IMU 2: OK
[INIT] IMU 3: OK
[INIT] Compass: OK
[INIT] Barometer: OK
[INIT] GNSS: Searching for fix...
[OK] All systems nominal
[SYS] Ready for arm
```

- [ ] **Boot messages appear**: Firmware executing
- [ ] **Sensor init messages**: At least 3 sensors report OK
- [ ] **Ready for arm**: Pre-flight checks complete
- [ ] **Telemetry flowing**: Heartbeat/attitude/position messages appear

### Telemetry Monitoring (10 Seconds Runtime)

**Expected telemetry pattern** (every 100 ms):
```
[HB] System: 42, Arm: 0, Mode: DISARMED
[ATT] Roll: 0.0°, Pitch: 0.0°, Yaw: 0.0°
[POS] Lat: -35.3632, Lon: 149.1652, Alt: 0.0m
[GPS] Fix: 0, Sats: 0
```

- [ ] **HEARTBEAT received**: Every 1 second
- [ ] **ATTITUDE updated**: Roll, pitch, yaw values shown
- [ ] **POSITION updated**: Latitude, longitude, altitude displayed
- [ ] **GPS status reported**: Fix type and satellite count
- [ ] **No dropouts**: Continuous message flow (no >2 second gaps)
- [ ] **Checksum valid**: No MAVLink errors reported

---

## Functional Testing Checklist

### Sensor Validation (With Board on Level Surface)

- [ ] **Accelerometer readings stable**: Around ±0.1 g variation
- [ ] **Gyroscope readings zero**: <±0.01 rad/s noise
- [ ] **Compass heading stable**: <±5° variation over 10 seconds
- [ ] **Barometer stable**: Altitude constant within ±0.5m
- [ ] **All three IMUs agree**: <0.1 g difference between units

### Arm/Disarm Sequence (Via Telemetry)

**From terminal**:
```bash
# Send ARM command via MAVLink
./monitor.sh  # Watch for response
```

- [ ] **ARM command accepted**: Mode changes to ARMED
- [ ] **Motors inhibited**: No unintended motor spin
- [ ] **LED indicator** (if present): Changes from green to amber
- [ ] **Disarm command works**: Reverts to DISARMED mode
- [ ] **Safety arming logic**: Can't arm with pitch > 30°

### Motor Test (Tethered or on Test Stand)

- [ ] **Motor 1 spinner**: Clockwise rotation at 50% throttle
- [ ] **Motor 2 spinner**: Counter-clockwise rotation
- [ ] **Motor 3 spinner**: Clockwise rotation
- [ ] **Motor 4 spinner**: Counter-clockwise rotation
- [ ] **No asymmetry**: All motors spin at same speed for same command
- [ ] **Throttle response**: <200 ms latency from command to motor change
- [ ] **PWM frequency correct**: 400 Hz (2.5 ms period) for servo output

### Control Response (Manual Commands)

- [ ] **Roll command**: Controlled roll rate response (~45°/s per max input)
- [ ] **Pitch command**: Controlled pitch rate response
- [ ] **Yaw command**: Controlled yaw rate response
- [ ] **Throttle command**: Motor power scales smoothly with stick
- [ ] **No oscillation**: Control stable without hunting
- [ ] **Command latency**: <150 ms from input to motor action

---

## Flight Readiness Checklist (PRE-FLIGHT)

### Hardware Inspection
- [ ] **Propellers attached**: Secured with safety clips
- [ ] **Motor balance**: Each motor spins smoothly at idle
- [ ] **Frame integrity**: No cracks or loose components
- [ ] **Battery charged**: Full capacity confirmed
- [ ] **Battery secured**: Strap fastened, won't shift during flight
- [ ] **Antenna clear**: GPS antenna has sky view
- [ ] **Serial cable disconnected**: Monitor disconnected from aircraft
- [ ] **All connections tight**: No vibration-induced looseness

### Firmware Verification
- [ ] **Correct firmware loaded**: Version matches deployment
- [ ] **Parameters tuned**: config.h parameters match intended flight profile
- [ ] **Failsafe configured**: RTH radius and altitude set correctly
- [ ] **Geofence disabled** (if not needed): Or radius appropriate
- [ ] **Control gains reasonable**: No extreme values in PID
- [ ] **Sensor calibration current**: Within last 7 days

### Pre-Flight Test (Auto-run Checklist)
```bash
# Tethered on test stand, 30 seconds
```

- [ ] **Accelerometer test**: Tilt aircraft, watch accelerometer respond
- [ ] **Gyroscope test**: Rotate aircraft slowly, gyroscope tracks motion
- [ ] **Compass test**: Rotate yaw, compass heading updates smoothly
- [ ] **Barometer test**: Lift aircraft vertically, altitude increases
- [ ] **EKF convergence**: Position estimate stabilizes within 5 seconds
- [ ] **Motor test sequence**: 25% → 50% → 75% → 100% throttle
- [ ] **Control responsiveness**: Test pitch/roll/yaw commands

---

## First Flight Execution Checklist

### Launch Area Preparation
- [ ] **Large open space**: Minimum 100m x 100m clear area
- [ ] **No obstacles**: Trees, buildings, people cleared
- [ ] **Wind acceptable**: <5 m/s for first flight
- [ ] **Weather clear**: Dry conditions, no rain
- [ ] **Spectators briefed**: Everyone in safe zone outside 50m radius
- [ ] **Emergency plan**: Know how to recover if things go wrong
- [ ] **First aid available**: Someone trained in basic response
- [ ] **Camera ready** (optional): For post-flight analysis

### Ground Station Setup
- [ ] **GCS software started**: QGroundControl or equivalent connected
- [ ] **MAVLink connection verified**: Vehicle visible in map
- [ ] **Geofence map displayed**: Launch point marked
- [ ] **Failsafe action confirmed**: RTH altitude set appropriately
- [ ] **Headset/radio ready**: Communication with safety observer

### Final Aircraft Check
- [ ] **Battery fully charged**: 100% capacity confirmed
- [ ] **Propellers spin freely**: Manual pre-flight spin test
- [ ] **Serial monitor closed**: /dev/ttyUSB0 released
- [ ] **Antenna oriented**: Helical or patch antenna upright
- [ ] **Aircraft level**: On flat ground before armed test

### Armed Flight Test (STABILIZE Mode)
1. **Command ARM** via RC or GCS
   - [ ] **Motors spool up**: Steady whine, no stuttering
   - [ ] **Response immediate**: <100 ms from command to motors
   - [ ] **All 4 motors active**: Can hear each motor

2. **Gentle throttle increase** (2 m/s vertical climb)
   - [ ] **Aircraft lifts smoothly**: No sudden lurches
   - [ ] **Height gauge active**: Altitude increasing in telemetry
   - [ ] **Attitude stable**: Roll/pitch remain near zero
   - [ ] **No vibration**: Smooth flight without oscillation

3. **Pitch command test** (gentle 10° forward tilt)
   - [ ] **Aircraft responds**: Pitches to commanded angle
   - [ ] **Altitude maintained**: Throttle auto-compensates
   - [ ] **Recovery smooth**: Returns to level within 1 second

4. **Roll command test** (gentle 10° right roll)
   - [ ] **Aircraft responds**: Rolls to commanded angle
   - [ ] **Lateral drift minimal**: No significant sideways movement
   - [ ] **Recovery smooth**: Auto-levels within 1 second

5. **Descend and land**
   - [ ] **Throttle reduction works**: Gradual descent
   - [ ] **Ground clearance**: Stop descent 1 meter above ground
   - [ ] **Final touch-down**: Gentle contact with landing surface
   - [ ] **Disarm sequence**: Command DISARM and motors stop

### Post-Flight Checks
- [ ] **Aircraft intact**: No damage or loose parts
- [ ] **Motors cool**: Can touch motor casings
- [ ] **No warning lights**: LED status normal
- [ ] **Telemetry complete**: Flight log shows full mission
- [ ] **Battery voltage nominal**: No brown-out during flight
- [ ] **Analysis needed?**: Review if any anomalies noted

---

## Data Analysis Checklist (Post-FLIGHT)

### Telemetry Log Review
- [ ] **Download flight log**: From GCS or via USB
- [ ] **Parse MAVLink packets**: Verify message structure
- [ ] **Plot time series**: Attitude, altitude, speed trends

**Key metrics to verify**:
- [ ] **GPS accuracy**: Position noise <5 meters RMS
- [ ] **EKF convergence**: Covariance diagonal values <10
- [ ] **Control stability**: No oscillations >10% amplitude
- [ ] **Motor balance**: All 4 motors output within 2% of mean
- [ ] **Attitude accuracy**: Gyro-accelerometer agreement <2°

### Performance Metrics
```
Flight Duration: _____ seconds
Max Altitude: _____ meters
Max Speed: _____ m/s
Battery Used: _____ % capacity
CPU Load: _____ % (from log)
EKF State Time: _____ ms average
```

- [ ] **Performance acceptable**: Meets design targets
- [ ] **No anomalies**: Review log for warnings/errors
- [ ] **Next iteration planned**: List any tuning changes needed

---

## Troubleshooting Quick Reference

| Symptom | Check | Fix |
|---------|-------|-----|
| No telemetry output | UART connection | Verify PA9/PA10 connected, restart monitor |
| Motors don't spin | Arming sequence | Hold sticks in ARM position 2 seconds |
| Asymmetric drift | Motor balance | Reduce individual motor PWM scale |
| EKF divergence | Sensor noise | Increase EKF_MEAS_NOISE_* in config.h |
| GPS won't lock | Antenna placement | Clear sky view, move 1m from magnets |
| Compass heading jumps | Magnetic interference | Keep compass away from motors |
| Altitude varies | Barometer noise | Increase EKF_MEAS_NOISE_BAROMETER |

---

## Sign-Off Documentation

### Pre-Build Verification
```
Date: ___________
Technician: ___________
Environment Checked: [ ]
Workspace Ready: [ ]
Documentation Reviewed: [ ]
```

### Build Verification
```
Date: ___________
Build Type: [ ] Release [ ] Debug [ ] SITL [ ] Tests
Result: [ ] PASS [ ] FAIL
Build Time: ___________
Binary Size: ___________
Warnings/Errors: [ ] None [ ] Minor [ ] Critical
```

### Deployment Verification
```
Date: ___________
Deployment Method: [ ] STM32CubeProgrammer [ ] OpenOCD [ ] J-Link
Hardware: [ ] STM32H745 [ ] Pixhawk v5
UART Connection: [ ] Verified
Telemetry Output: [ ] Received
Sensor Status: [ ] All OK [ ] Some issues [ ] Failed
```

### First Flight Summary
```
Date: ___________
Location: ___________
Duration: ___________
Mode: [ ] Manual [ ] Stabilize [ ] Auto [ ] RTH
Result: [ ] Success [ ] Partial Success [ ] Failed
Issues Encountered: _________________________________
Recommendations: ___________________________________
```

---

## References

- **Build**: [build.sh](build.sh), [CMakeLists.txt](CMakeLists.txt)
- **Deploy**: [deploy.sh](deploy.sh), [monitor.sh](monitor.sh)
- **Config**: [config/config.h](config/config.h), [config/stm32h745.cmake](config/stm32h745.cmake)
- **Docs**: [QUICK_START.md](QUICK_START.md), [README.md](README.md), [TROUBLESHOOTING.md](TROUBLESHOOTING.md)

---

**This checklist covers: Environment setup → Build verification → Deployment → Testing → Flight readiness**

**Estimated total execution time**: 2-3 hours (first-time with debug)

**Recommendation**: Print this checklist and mark off items as completed
