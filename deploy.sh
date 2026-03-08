#!/bin/bash
# deploy.sh - STM32H745 Firmware Deployment Script

set -e

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# Configuration
FIRMWARE_BIN="build/ucav_fc_firmware.bin"
FIRMWARE_ELF="build/ucav_fc_firmware.elf"
FLASH_OFFSET="0x08000000"
OPENOCD_CONFIG="openocd_stm32h745.cfg"

echo -e "${BLUE}=== UCAV Flight Controller Firmware Deployment ===${NC}"
echo ""

# Function to print section headers
print_header() {
    echo -e "${YELLOW}$1${NC}"
}

# Function to print success
print_success() {
    echo -e "${GREEN}✓${NC} $1"
}

# Function to print error and exit
print_error() {
    echo -e "${RED}✗${NC} $1"
    exit 1
}

# Check if firmware exists
if [ ! -f "$FIRMWARE_BIN" ]; then
    print_error "Firmware binary not found: $FIRMWARE_BIN"
fi

if [ ! -f "$FIRMWARE_ELF" ]; then
    print_error "Firmware ELF not found: $FIRMWARE_ELF"
fi

print_success "Firmware files found"
echo ""

# Display firmware info
print_header "Firmware Information:"
FW_SIZE=$(stat -f%z "$FIRMWARE_BIN" 2>/dev/null || stat -c%s "$FIRMWARE_BIN")
echo "  Binary size: $FW_SIZE bytes"

if command -v arm-none-eabi-readelf &> /dev/null; then
    echo "  Entry point: $(arm-none-eabi-readelf -h "$FIRMWARE_ELF" | grep 'Entry point' | awk '{print $NF}')"
fi

echo ""

# Menu for deployment method
print_header "Select Deployment Method:"
echo "1) STM32CubeProgrammer (recommended)"
echo "2) OpenOCD"
echo "3) J-Link"
echo "4) Manual using ST-Link Utility"
echo "5) Display firmware info only"
read -p "Choice [1-5]: " choice

case $choice in
    1)
        print_header "Deploying with STM32CubeProgrammer..."
        
        if ! command -v STM32_Programmer_CLI &> /dev/null; then
            print_error "STM32CubeProgrammer not found in PATH"
        fi
        
        # Connect to STM32
        echo "Connecting to STM32H745..."
        STM32_Programmer_CLI -c port=SWD freq=4000 mode=UR
        
        # Erase Flash
        echo "Erasing Flash memory..."
        STM32_Programmer_CLI -c port=SWD freq=4000 -e all
        
        # Program Flash
        echo "Programming Flash with firmware..."
        STM32_Programmer_CLI -c port=SWD freq=4000 -d "$FIRMWARE_BIN" "$FLASH_OFFSET"
        
        # Verify
        echo "Verifying Flash..."
        STM32_Programmer_CLI -c port=SWD freq=4000 -v "$FIRMWARE_BIN" "$FLASH_OFFSET"
        
        print_success "Firmware deployed successfully!"
        print_success "Resetting device..."
        STM32_Programmer_CLI -c port=SWD freq=4000 -rst
        ;;
        
    2)
        print_header "Deploying with OpenOCD..."
        
        if ! command -v openocd &> /dev/null; then
            print_error "OpenOCD not found in PATH"
        fi
        
        # Check if config file exists, otherwise create default
        if [ ! -f "$OPENOCD_CONFIG" ]; then
            print_error "Config file not found: $OPENOCD_CONFIG"
            echo "Creating default configuration..."
            cat > "$OPENOCD_CONFIG" << 'EOF'
source [find interface/stlink.cfg]
source [find target/stm32h7x.cfg]
init
reset init
EOF
        fi
        
        # Start OpenOCD with flash script
        FLASH_SCRIPT="/tmp/flash_stm32h745.ocd"
        cat > "$FLASH_SCRIPT" << EOF
program $FIRMWARE_BIN verify reset exit 0x08000000
EOF
        
        echo "Starting OpenOCD..."
        openocd -f "$OPENOCD_CONFIG" -f "$FLASH_SCRIPT"
        
        print_success "Firmware deployed successfully via OpenOCD!"
        ;;
        
    3)
        print_header "Deploying with J-Link..."
        
        if ! command -v JLink &> /dev/null; then
            print_error "J-Link not found in PATH"
        fi
        
        # Create J-Link script
        JLINK_SCRIPT="/tmp/flash_stm32h745.jlink"
        cat > "$JLINK_SCRIPT" << EOF
device STM32H745XIK
if usb==0
  usb
endif
connect
erase
loadfile $FIRMWARE_BIN 0x08000000
verify
reset
exit
EOF
        
        echo "Starting J-Link..."
        JLink -commandfile "$JLINK_SCRIPT"
        
        print_success "Firmware deployed successfully via J-Link!"
        ;;
        
    4)
        print_header "Manual Deployment Instructions:"
        echo ""
        echo "Using ST-Link Utility or STM32Cube IDE:"
        echo "  1. Import $FIRMWARE_ELF into your IDE"
        echo "  2. Connect ST-Link to STM32H745 (SWD: CLK, DIO, GND)"
        echo "  3. Select target device: STM32H745XIK"
        echo "  4. Download/Flash program to device"
        echo "  5. Verify Flash memory"
        echo ""
        echo "Pinout:"
        echo "  PA13 (SWDIO)  -> ST-Link SWDIO"
        echo "  PA14 (SWDCLK) -> ST-Link SWDCLK"
        echo "  GND           -> ST-Link GND"
        echo ""
        echo "Firmware will be automatically loaded at address: $FLASH_OFFSET"
        ;;
        
    5)
        print_header "Firmware Information:"
        echo ""
        echo "Binary file:   $FIRMWARE_BIN"
        echo "Size:          $FW_SIZE bytes"
        
        if command -v arm-none-eabi-size &> /dev/null; then
            echo ""
            echo "Memory Usage:"
            arm-none-eabi-size -B "$FIRMWARE_ELF"
        fi
        
        if command -v arm-none-eabi-objdump &> /dev/null; then
            echo ""
            echo "Disassembly (first 100 lines):"
            arm-none-eabi-objdump -d "$FIRMWARE_ELF" | head -100
        fi
        ;;
        
    *)
        print_error "Invalid choice"
        ;;
esac

echo ""
print_header "Deployment Information:"
echo ""
echo "After deployment:"
echo "  1. Monitor serial output (UART1 @ 57600 baud)"
echo "  2. Connect ground station software (QGroundControl, Mission Planner)"
echo "  3. Verify vehicle is armed and responding to commands"
echo "  4. Start with manual stabilize mode flight"
echo ""
echo "Serial connection:"
echo "  Device: /dev/ttyUSB0 or COM3 (depends on your system)"
echo "  Baud rate: 57600"
echo "  Data bits: 8"
echo "  Stop bits: 1"
echo "  Parity: None"
echo ""
echo "Next commands:"
echo "  ./monitor.sh          - Monitor serial output"
echo "  ./test_firmware.sh    - Run basic test sequence"
echo ""
