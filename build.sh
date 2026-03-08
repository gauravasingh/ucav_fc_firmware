#!/bin/bash
# build.sh - Build script for UCAV Flight Controller Firmware

set -e  # Exit on error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Configuration
BUILD_DIR="build"
TARGET_BOARD=${1:-stm32h745}
BUILD_TYPE=${2:-Release}
PARALLEL_JOBS=${3:-4}

echo -e "${YELLOW}=== UCAV Flight Controller Build System ===${NC}"
echo "Target Board: $TARGET_BOARD"
echo "Build Type:  $BUILD_TYPE"
echo "Jobs:        $PARALLEL_JOBS"
echo ""

# Check prerequisites
echo -e "${YELLOW}Checking prerequisites...${NC}"

if ! command -v arm-none-eabi-gcc &> /dev/null; then
    echo -e "${RED}ERROR: arm-none-eabi-gcc not found${NC}"
    echo "Install with: sudo apt-get install arm-none-eabi-gcc arm-none-eabi-g++"
    exit 1
fi

if ! command -v cmake &> /dev/null; then
    echo -e "${RED}ERROR: cmake not found${NC}"
    echo "Install with: sudo apt-get install cmake"
    exit 1
fi

ARM_GCC_VERSION=$(arm-none-eabi-gcc --version | head -1)
echo -e "${GREEN}✓${NC} $ARM_GCC_VERSION"

CMAKE_VERSION=$(cmake --version | head -1)
echo -e "${GREEN}✓${NC} $CMAKE_VERSION"

echo ""

# Create build directory
if [ ! -d "$BUILD_DIR" ]; then
    echo -e "${YELLOW}Creating build directory...${NC}"
    mkdir -p "$BUILD_DIR"
fi

cd "$BUILD_DIR"

# Configure CMake
echo -e "${YELLOW}Configuring CMake...${NC}"
cmake .. \
    -DTARGET_BOARD="$TARGET_BOARD" \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -G "Unix Makefiles"

echo -e "${GREEN}✓ CMake configured${NC}"
echo ""

# Build
echo -e "${YELLOW}Building firmware...${NC}"
cmake --build . --parallel "$PARALLEL_JOBS"

echo -e "${GREEN}✓ Build successful${NC}"
echo ""

# Display output files
echo -e "${YELLOW}Build artifacts:${NC}"
if [ -f "ucav_fc_firmware.elf" ]; then
    ELF_SIZE=$(stat -f%z ucav_fc_firmware.elf 2>/dev/null || stat -c%s ucav_fc_firmware.elf 2>/dev/null)
    echo -e "${GREEN}✓${NC} ucav_fc_firmware.elf (${ELF_SIZE} bytes)"
fi

if [ -f "ucav_fc_firmware.bin" ]; then
    BIN_SIZE=$(stat -f%z ucav_fc_firmware.bin 2>/dev/null || stat -c%s ucav_fc_firmware.bin 2>/dev/null)
    echo -e "${GREEN}✓${NC} ucav_fc_firmware.bin (${BIN_SIZE} bytes)"
fi

echo ""
echo -e "${GREEN}=== Build Complete ===${NC}"
echo ""
echo "Next steps:"
echo "  1. For hardware flashing:"
echo "     OpenOCD or STM32CubeProgrammer"
echo "  2. For testing:"
echo "     ./test_ekf or ./ucav_fc_sitl"
echo ""
