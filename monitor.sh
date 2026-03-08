#!/bin/bash
# monitor.sh - Serial Monitor for UCAV Flight Controller

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Configuration
BAUDRATE=57600
DEFAULT_PORT="/dev/ttyUSB0"

# Try to detect serial port
detect_port() {
    if [ -e "/dev/ttyUSB0" ]; then
        echo "/dev/ttyUSB0"
    elif [ -e "/dev/ttyACM0" ]; then
        echo "/dev/ttyACM0"
    elif [ -e "/dev/cu.usbserial-"* ]; then
        ls /dev/cu.usbserial-* | head -1
    else
        echo ""
    fi
}

# Get port from argument or auto-detect
PORT="${1:-$(detect_port)}"

if [ -z "$PORT" ]; then
    echo -e "${RED}Error: No serial port detected${NC}"
    echo "Usage: ./monitor.sh [PORT]"
    echo "Example: ./monitor.sh /dev/ttyUSB0"
    exit 1
fi

if [ ! -e "$PORT" ]; then
    echo -e "${RED}Error: Serial port not found: $PORT${NC}"
    exit 1
fi

echo -e "${GREEN}=== UCAV Flight Controller Serial Monitor ===${NC}"
echo "Port: $PORT"
echo "Baud Rate: $BAUDRATE"
echo "Press Ctrl+C to exit"
echo ""

# Use screen, minicom, or picocom depending on availability
if command -v screen &> /dev/null; then
    echo -e "${YELLOW}Using screen...${NC}"
    screen "$PORT" "$BAUDRATE"
elif command -v minicom &> /dev/null; then
    echo -e "${YELLOW}Using minicom...${NC}"
    minicom -b "$BAUDRATE" -D "$PORT"
elif command -v picocom &> /dev/null; then
    echo -e "${YELLOW}Using picocom...${NC}"
    picocom -b "$BAUDRATE" "$PORT"
else
    echo -e "${RED}No terminal program found (screen, minicom, or picocom)${NC}"
    echo "Install with: sudo apt-get install screen"
    exit 1
fi
