#!/bin/bash
# Simple release creation script - works with pure CMake build system
# This replaces the complex CMake release target

set -e

# Colors for output
GREEN='\033[0;32m'
BLUE='\033[0;34m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${BLUE}Creating FMPP release...${NC}"

# Ensure we're in the project root
cd "$(dirname "$0")/.."

# Build directory
BUILD_DIR="build"
RELEASE_DIR="$BUILD_DIR/release"

# Configure a fresh checkout and ensure the release binary exists.
if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    cmake -S . -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF
fi
cmake --build "$BUILD_DIR" --config Release --target fmpp

# Create release directory
mkdir -p "$RELEASE_DIR"

# Get version information from cmake
VERSION_INFO=$(cmake --build "$BUILD_DIR" --target version 2>&1 | grep "Version:" || echo "Version:    unknown")
VERSION=$(echo "$VERSION_INFO" | sed 's/.*Version:    //' | sed 's/ .*//')

echo -e "${YELLOW}Version: $VERSION${NC}"

# Detect platform
UNAME_S=$(uname -s)
UNAME_M=$(uname -m)

if [ "$UNAME_S" = "Linux" ]; then
    PLATFORM="linux"
elif [ "$UNAME_S" = "Darwin" ]; then
    PLATFORM="darwin"
else
    PLATFORM="windows"
fi

if [ "$UNAME_M" = "x86_64" ]; then
    ARCH="amd64"
elif [ "$UNAME_M" = "aarch64" ]; then
    ARCH="arm64"
elif [ "$UNAME_M" = "armv7l" ]; then
    ARCH="armv7"
else
    ARCH="$UNAME_M"
fi

# Parse version for filename (remove special characters)
VERSION_SHORT="${VERSION%%-dev+*}"
VERSION_CLEAN="${VERSION_SHORT#v}"

# Create release filenames
RELEASE_BINARY="fmpp-${VERSION_CLEAN}-${PLATFORM}-${ARCH}"
RELEASE_INSTALLER="fmpp-${VERSION_CLEAN}-install.sh"
RELEASE_CHECKSUMS="fmpp-${VERSION_CLEAN}-SHA256SUMS"

# Copy binary
echo -e "${YELLOW}Creating release artifacts...${NC}"
cp "$BUILD_DIR/fmpp" "$RELEASE_DIR/$RELEASE_BINARY"
chmod +x "$RELEASE_DIR/$RELEASE_BINARY"
echo -e "${GREEN}✓ Created: $RELEASE_DIR/$RELEASE_BINARY${NC}"

# Copy installer
cp "install.sh" "$RELEASE_DIR/$RELEASE_INSTALLER"
chmod +x "$RELEASE_DIR/$RELEASE_INSTALLER"
echo -e "${GREEN}✓ Created: $RELEASE_DIR/$RELEASE_INSTALLER${NC}"

# Generate checksums
cd "$RELEASE_DIR"
sha256sum "$RELEASE_BINARY" "$RELEASE_INSTALLER" > "$RELEASE_CHECKSUMS"
echo -e "${GREEN}✓ Created: $RELEASE_DIR/$RELEASE_CHECKSUMS${NC}"

# List files
echo ""
echo -e "${BLUE}Release complete! Files created:${NC}"
ls -lh "$RELEASE_DIR/" 2>/dev/null || echo "Release directory: $RELEASE_DIR"
