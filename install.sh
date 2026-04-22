#!/bin/bash
# Unified script to install or uninstall the FMPP CLI tool.
# By default, downloads and installs the pre-built binary from GitHub.
# With -b flag, builds from source instead.
#
# Installation modes:
#   --system  - Install system-wide (uses sudo, installs to /usr/local/bin)
#   --user    - Install for current user (installs to $HOME/.local/bin)
#
# Usage examples:
#   ./install.sh install --system        # Download and install system-wide
#   ./install.sh install --user          # Download and install for current user
#   ./install.sh -b install --system     # Build from source and install system-wide
#   ./install.sh uninstall --system      # Uninstall system-wide

# Variables for GitHub repo
OWNER="nathansandev"
REPO="fmpp"
RELEASES_API="https://api.github.com/repos/$OWNER/$REPO/releases/latest"
DOWNLOAD_BASE="https://github.com/$OWNER/$REPO/releases/latest/download"

# Build configuration
INSTALL_PREFIX="/usr/local"
SOURCE_DIR="$(pwd)"
BUILD_DIR="$SOURCE_DIR/build"
CONFIG_DIR="/etc/fmpp"
DATA_DIR="/var/lib/fmpp"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Flags
BUILD_FROM_SOURCE=false

# Usage message
usage() {
    cat << EOF
Usage: $0 [options] {install|uninstall} [--system|--user]

Options:
  -b, --build      Build from source instead of downloading pre-built binary

Commands:
  install          Install FMPP
  uninstall        Uninstall FMPP

Installation Modes:
  --system         Install system-wide (uses sudo, installs to /usr/local/bin)
  --user           Install for current user (default; installs to \$HOME/.local/bin)

Examples:
  # Download and install system-wide (default)
  $0 install --system

  # Download and install for current user
  $0 install --user

  # Build from source and install system-wide
  $0 -b install --system

  # Build from source and install for current user
  $0 --build install --user

  # Uninstall
  $0 uninstall --system

EOF
    exit 1
}

# Check for at least one argument
if [ "$#" -lt 1 ]; then
    usage
fi

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -b|--build)
            BUILD_FROM_SOURCE=true
            shift
            ;;
        install|uninstall)
            ACTION="$1"
            shift
            ;;
        --system|--user)
            MODE="$1"
            shift
            ;;
        *)
            usage
            ;;
    esac
done

# Validate required arguments
if [ -z "$ACTION" ]; then
    usage
fi

# Default to user installation if mode is not specified
if [ -z "$MODE" ]; then
    MODE="--user"
fi

# Validate mode
if [ "$MODE" != "--system" ] && [ "$MODE" != "--user" ]; then
    usage
fi

# Set installation directory and whether to use sudo based on mode
if [ "$MODE" == "--system" ]; then
    INSTALL_DIR="/usr/local/bin"
    USE_SUDO=1
else
    INSTALL_DIR="$HOME/.local/bin"
    USE_SUDO=0
fi

# Function to check if a command succeeded
check_status() {
    if [ $? -ne 0 ]; then
        echo -e "${RED}Error: $1 failed${NC}"
        exit 1
    fi
}

# Function to add $HOME/.local/bin to PATH in the default shell RC file if it's not already in PATH
add_local_bin_to_path() {
    if ! echo "$PATH" | grep -q "$HOME/.local/bin"; then
        # Detect default shell and RC file
        if [ -n "$BASH_VERSION" ]; then
            RC_FILE="$HOME/.bashrc"
        elif [ -n "$ZSH_VERSION" ]; then
            RC_FILE="$HOME/.zshrc"
        else
            echo -e "${YELLOW}Warning: Could not detect your shell. Please add \$HOME/.local/bin to your PATH manually.${NC}"
            return
        fi
        echo "export PATH=\$PATH:\$HOME/.local/bin" >> "$RC_FILE"
        echo -e "${GREEN}Added \$HOME/.local/bin to PATH in $RC_FILE.${NC}"
    fi
}

# Function to detect distribution (for build from source)
detect_distro() {
    if [ ! -f /etc/os-release ]; then
        echo -e "${RED}Error: /etc/os-release not found. Unsupported distribution.${NC}"
        exit 1
    fi

    . /etc/os-release
    DISTRO=""
    case "$ID" in
        debian|ubuntu)
            DISTRO="debian"
            ;;
        fedora)
            DISTRO="fedora"
            ;;
        arch)
            DISTRO="arch"
            ;;
        opensuse|suse|opensuse-tumbleweed)
            DISTRO="suse"
            ;;
        *)
            echo -e "${RED}Error: Unsupported distribution: $ID${NC}"
            exit 1
            ;;
    esac
    echo -e "${BLUE}Detected distribution: $ID ($DISTRO-based)${NC}"
}

# Function to check if required dependencies are installed
check_dependencies() {
    local missing_deps=0

    # Check for required build tools
    for cmd in cmake make g++; do
        if ! command -v $cmd >/dev/null 2>&1; then
            echo -e "${YELLOW}Missing: $cmd${NC}"
            missing_deps=$((missing_deps + 1))
        fi
    done

    # Check for required development libraries
    if ! pkg-config --exists openssl 2>/dev/null && ! [ -f "/usr/include/openssl/ssl.h" ]; then
        echo -e "${YELLOW}Missing: OpenSSL development headers${NC}"
        missing_deps=$((missing_deps + 1))
    fi

    if ! pkg-config --exists sqlite3 2>/dev/null && ! [ -f "/usr/include/sqlite3.h" ]; then
        echo -e "${YELLOW}Missing: SQLite3 development headers${NC}"
        missing_deps=$((missing_deps + 1))
    fi

    return $missing_deps
}

# Function to install dependencies (for build from source)
install_dependencies() {
    echo -e "${YELLOW}Checking dependencies...${NC}"

    if check_dependencies; then
        echo -e "${GREEN}All dependencies are already installed!${NC}"
        return 0
    fi

    echo -e "${YELLOW}Installing dependencies for $DISTRO...${NC}"
    case "$DISTRO" in
        debian)
            sudo apt update || check_status "Updating package list"
            sudo apt install -y build-essential cmake libssl-dev libsqlite3-dev || check_status "Installing dependencies"
            ;;
        fedora)
            sudo dnf install -y gcc-c++ cmake openssl-devel sqlite-devel || check_status "Installing dependencies"
            ;;
        arch)
            sudo pacman -Sy --noconfirm base-devel cmake openssl sqlite || check_status "Installing dependencies"
            ;;
        suse)
            sudo zypper refresh || check_status "Refreshing package list"
            sudo zypper install -y gcc-c++ cmake libopenssl-devel sqlite3-devel || check_status "Installing dependencies"
            ;;
    esac
    echo -e "${GREEN}Dependencies installed successfully!${NC}"
}

# Install function (download pre-built binary)
install_from_download() {
    echo -e "${BLUE}Starting FMPP installation (from pre-built binary)...${NC}"

    # Create installation directory if it doesn't exist
    if [ "$USE_SUDO" -eq 1 ]; then
        sudo mkdir -p "$INSTALL_DIR" || check_status "Creating system install directory $INSTALL_DIR"
    else
        mkdir -p "$INSTALL_DIR" || check_status "Creating user install directory $INSTALL_DIR"
    fi

    # Resolve the versioned binary name from the latest release
    echo -e "${YELLOW}Querying latest release from GitHub...${NC}"
    BINARY_NAME=$(curl -sL "$RELEASES_API" | grep -oP '"name":\s*"fmpp-[0-9]+\.[0-9]+\.[0-9]+-linux-amd64"' | head -1 | grep -oP 'fmpp-[0-9]+\.[0-9]+\.[0-9]+-linux-amd64')

    if [ -z "$BINARY_NAME" ]; then
        echo -e "${RED}Error: Could not find a release binary for your platform.${NC}"
        exit 1
    fi

    DOWNLOAD_URL="$DOWNLOAD_BASE/$BINARY_NAME"
    echo -e "${YELLOW}Downloading $BINARY_NAME...${NC}"
    curl -sL -o "$BINARY_NAME" "$DOWNLOAD_URL" || check_status "Downloading FMPP"
    chmod +x "$BINARY_NAME" || check_status "Setting executable permission"

    # Install as 'fmpp'
    if [ "$USE_SUDO" -eq 1 ]; then
        sudo mv "$BINARY_NAME" "$INSTALL_DIR/fmpp" || check_status "Moving binary to $INSTALL_DIR"
    else
        mv "$BINARY_NAME" "$INSTALL_DIR/fmpp" || check_status "Moving binary to $INSTALL_DIR"
        add_local_bin_to_path
    fi

    echo -e "${GREEN}✓ FMPP installed successfully in $INSTALL_DIR!${NC}"
    echo -e "${BLUE}Run 'fmpp --help' for usage instructions.${NC}"
}

# Install function (build from source)
install_from_source() {
    echo -e "${BLUE}Starting FMPP installation (building from source)...${NC}"

    # Detect distribution
    detect_distro

    # Ensure required directories exist
    echo -e "${YELLOW}Creating necessary directories...${NC}"

    if [ "$USE_SUDO" -eq 1 ]; then
        # System installation - use /etc and /var/lib
        sudo mkdir -p "$CONFIG_DIR" || check_status "Creating $CONFIG_DIR"
        sudo mkdir -p "$DATA_DIR" || check_status "Creating $DATA_DIR"
    else
        # User installation - use ~/.config and ~/.local/share
        CONFIG_DIR="$HOME/.config/fmpp"
        DATA_DIR="$HOME/.local/share/fmpp"
        mkdir -p "$CONFIG_DIR" || check_status "Creating $CONFIG_DIR"
        mkdir -p "$DATA_DIR" || check_status "Creating $DATA_DIR"
    fi

    mkdir -p "$BUILD_DIR" || check_status "Creating $BUILD_DIR"

    # Install dependencies
    install_dependencies

    # Build the project
    echo -e "${YELLOW}Building FMPP...${NC}"
    cd "$BUILD_DIR" || check_status "Changing to build directory"
    cmake .. -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" -DBUILD_TESTS=OFF || check_status "Running cmake"
    make fmpp || check_status "Running make fmpp"

    # Install files using the built CMake binary
    echo -e "${YELLOW}Installing FMPP...${NC}"

    if [ "$USE_SUDO" -eq 1 ]; then
        # System installation - use CMake install
        cd "$BUILD_DIR" || check_status "Changing to build directory"
        sudo make install || check_status "Installing FMPP with CMake"
    else
        # User installation - manually copy to user directory
        cp "$BUILD_DIR/fmpp" "$INSTALL_DIR/fmpp" || check_status "Copying fmpp binary"
        add_local_bin_to_path
    fi

    # Ensure config file exists
    if [ ! -f "$CONFIG_DIR/fmpp.conf" ]; then
        echo -e "${YELLOW}Creating default config file...${NC}"
        if [ "$USE_SUDO" -eq 1 ]; then
            sudo mkdir -p "$CONFIG_DIR" || check_status "Creating $CONFIG_DIR"
        fi

        CONF_FILE="$CONFIG_DIR/fmpp.conf"
        if [ "$USE_SUDO" -eq 1 ]; then
            sudo tee "$CONF_FILE" > /dev/null <<EOF
# File Monitor ++ configuration
db_path=$DATA_DIR/fmpp.db
monitor_dir=/var/www
exclude=*.log,build/*
interval=60
EOF
            sudo chmod 644 "$CONF_FILE" || check_status "Setting permissions of fmpp.conf"
        else
            tee "$CONF_FILE" > /dev/null <<EOF
# File Monitor ++ configuration
db_path=$DATA_DIR/fmpp.db
monitor_dir=$HOME/Documents
exclude=*.log,build/*,node_modules/*
interval=60
EOF
            chmod 644 "$CONF_FILE" || check_status "Setting permissions of fmpp.conf"
        fi
    fi

    # Verify installation
    if command -v fmpp >/dev/null 2>&1; then
        echo -e "${GREEN}✓ FMPP installed successfully!${NC}"
        echo -e "${BLUE}Run 'fmpp --help' for usage instructions.${NC}"
    else
        echo -e "${RED}Installation completed, but fmpp binary not found in PATH.${NC}"
        echo -e "${YELLOW}Try running: export PATH=\$PATH:$INSTALL_DIR${NC}"
        exit 1
    fi
}

# Install function (main dispatcher)
install_fmpp() {
    if [ "$BUILD_FROM_SOURCE" = true ]; then
        install_from_source
    else
        install_from_download
    fi
}

# Uninstall function
uninstall_fmpp() {
    echo -e "${BLUE}Starting FMPP uninstallation...${NC}"

    # Remove binary
    if [ "$USE_SUDO" -eq 1 ]; then
        sudo rm -f "$INSTALL_DIR/fmpp" || check_status "Removing binary from $INSTALL_DIR"
        # Also check standard system location
        sudo rm -f "$INSTALL_PREFIX/bin/fmpp"
        # Remove system config and data directories
        sudo rm -rf "/etc/fmpp" || check_status "Removing /etc/fmpp"
        sudo rm -rf "/var/lib/fmpp" || check_status "Removing /var/lib/fmpp"
    else
        rm -f "$INSTALL_DIR/fmpp" || check_status "Removing binary from $INSTALL_DIR"
        # Remove user config and data directories
        rm -rf "$HOME/.config/fmpp" 2>/dev/null
        rm -rf "$HOME/.local/share/fmpp" 2>/dev/null
    fi

    # Clean build directory if it exists
    if [ -d "$BUILD_DIR" ]; then
        echo -e "${YELLOW}Cleaning build directory...${NC}"
        rm -rf "$BUILD_DIR" || check_status "Cleaning build directory"
    fi

    echo -e "${GREEN}✓ FMPP uninstalled successfully from $INSTALL_DIR!${NC}"
}

# Main script logic
case "$ACTION" in
    install)
        install_fmpp
        ;;
    uninstall)
        uninstall_fmpp
        ;;
    *)
        usage
        ;;
esac

exit 0
