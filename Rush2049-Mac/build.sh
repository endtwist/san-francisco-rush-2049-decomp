#!/bin/bash

# Rush 2049 Mac Rebuild - Build Script

set -e

echo "========================================="
echo "San Francisco Rush 2049 - Mac Rebuild"
echo "========================================="
echo ""

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Check for Swift
if ! command -v swift &> /dev/null; then
    echo -e "${RED}Error: Swift is not installed${NC}"
    echo "Please install Xcode from the App Store"
    exit 1
fi

echo -e "${GREEN}✓${NC} Swift found: $(swift --version | head -1)"

# Check for Metal
if ! xcrun --show-sdk-path &> /dev/null; then
    echo -e "${RED}Error: Xcode command line tools not found${NC}"
    echo "Run: xcode-select --install"
    exit 1
fi

echo -e "${GREEN}✓${NC} Xcode SDK found: $(xcrun --show-sdk-path)"

# Navigate to project directory
cd "$(dirname "$0")"

# the game code (../game, compiled in place; docs/061 sec 2)
echo ""
echo "Building gamecore -> .gamecore/libgamecore_app.a ..."
./scripts/build_gamecore.sh

# Clean build directory only on request (./build.sh clean|release clean)
if [ "$1" == "clean" ] || [ "$2" == "clean" ]; then
    echo "Cleaning build directory..."
    rm -rf .build
fi

# Build
echo "Building..."
if [ "$1" == "release" ]; then
    swift build -c release
else
    swift build
fi

echo ""
echo -e "${GREEN}Build complete!${NC}"
echo ""
echo "To run the game (docs/061-app-integration.md):"
echo "  swift run            # menus"
echo "  RUSH_VENUE=track2 swift run   # straight into a venue"
echo "Tests: swift test ; RUSH_SELFTEST=physics .build/debug/Rush2049"
echo ""
echo "To run with release optimizations:"
echo "  swift run --configuration release"
echo ""
