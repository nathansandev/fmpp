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
RAW_BASE="https://raw.githubusercontent.com/$OWNER/$REPO"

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
PURGE_DATA=false

# Usage message
usage() {
    cat << EOF
Usage: $0 [options] {install|uninstall} [--system|--user]

Options:
  -b, --build      Build from source instead of downloading pre-built binary
  --purge          Remove config and stored data during uninstall

Commands:
  install          Install FMPP
  uninstall        Uninstall FMPP

Installation Modes:
  --system         Install system-wide and install a disabled systemd unit
  --user           Install for current user (default; no system service)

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
        --purge)
            PURGE_DATA=true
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

    # shellcheck source=/etc/os-release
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
        opensuse|opensuse-leap|opensuse-tumbleweed|suse)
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

    if [ "$(uname -s)" != "Linux" ] || [ "$(uname -m)" != "x86_64" ]; then
        echo -e "${RED}Error: Prebuilt releases are currently available for Linux x86_64 only. Use --build on a supported Linux distribution.${NC}"
        exit 1
    fi

    # Create installation directory if it doesn't exist
    if [ "$USE_SUDO" -eq 1 ]; then
        sudo mkdir -p "$INSTALL_DIR" || check_status "Creating system install directory $INSTALL_DIR"
    else
        mkdir -p "$INSTALL_DIR" || check_status "Creating user install directory $INSTALL_DIR"
    fi

    # Resolve the release version and binary digest from GitHub's release metadata.
    echo -e "${YELLOW}Querying latest release from GitHub...${NC}"
    RELEASE_JSON=$(curl --fail --location --silent --show-error "$RELEASES_API") || check_status "Querying latest GitHub release"
    if ! command -v python3 >/dev/null 2>&1; then
        echo -e "${RED}Error: python3 is required to read release metadata and verify the binary.${NC}"
        exit 1
    fi

    RELEASE_INFO=$(python3 -c 'import json, re, sys
release = json.load(sys.stdin)
assets = release.get("assets", [])
asset = next((item for item in assets if item.get("name") == "fmpp"), None)
if asset is None:
    asset = next((item for item in assets if re.fullmatch(r"fmpp-[0-9]+\.[0-9]+\.[0-9]+-linux-amd64", item.get("name", ""))), None)
if asset is None:
    raise SystemExit("Release does not contain the fmpp binary asset")
print(release.get("tag_name", ""))
print(asset.get("name", ""))
print(asset.get("digest", ""))' <<< "$RELEASE_JSON") || check_status "Reading release metadata"
    RELEASE_TAG="$(printf '%s\n' "$RELEASE_INFO" | sed -n '1p')"
    BINARY_ASSET="$(printf '%s\n' "$RELEASE_INFO" | sed -n '2p')"
    BINARY_DIGEST="$(printf '%s\n' "$RELEASE_INFO" | sed -n '3p')"
    if [[ ! "$RELEASE_TAG" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
        echo -e "${RED}Error: Latest release has an unsupported version tag: $RELEASE_TAG${NC}"
        exit 1
    fi
    EXPECTED_SHA256="${BINARY_DIGEST#sha256:}"
    if [[ ! "$EXPECTED_SHA256" =~ ^[0-9a-fA-F]{64}$ ]]; then
        echo -e "${RED}Error: GitHub did not provide a valid SHA-256 digest for the fmpp binary.${NC}"
        exit 1
    fi

    DOWNLOAD_URL="$DOWNLOAD_BASE/$BINARY_ASSET"
    DOWNLOAD_DIR=$(mktemp -d) || check_status "Creating temporary download directory"
    trap 'rm -rf "$DOWNLOAD_DIR"' EXIT
    echo -e "${YELLOW}Downloading FMPP $RELEASE_TAG...${NC}"
    curl --fail --location --silent --show-error -o "$DOWNLOAD_DIR/fmpp" "$DOWNLOAD_URL" || check_status "Downloading FMPP"
    if ! (cd "$DOWNLOAD_DIR" && printf '%s  %s\n' "$EXPECTED_SHA256" fmpp | sha256sum --check --status -); then
        echo -e "${RED}Error: Release checksum verification failed.${NC}"
        exit 1
    fi
    chmod +x "$DOWNLOAD_DIR/fmpp" || check_status "Setting executable permission"

    # Install as 'fmpp'
    if [ "$USE_SUDO" -eq 1 ]; then
        sudo install -m 0755 "$DOWNLOAD_DIR/fmpp" "$INSTALL_DIR/fmpp" || check_status "Installing binary in $INSTALL_DIR"
    else
        install -m 0755 "$DOWNLOAD_DIR/fmpp" "$INSTALL_DIR/fmpp" || check_status "Installing binary in $INSTALL_DIR"
        add_local_bin_to_path
    fi

    ensure_default_config
    install_system_service

    echo -e "${GREEN}✓ FMPP installed successfully in $INSTALL_DIR!${NC}"
    echo -e "${BLUE}Run 'fmpp --help' for usage instructions.${NC}"
}

# System installs include the service unit but leave it disabled until the user
# configures a monitoring directory and explicitly enables it.
install_system_service() {
    if [ "$USE_SUDO" -ne 1 ]; then
        return
    fi

    echo -e "${YELLOW}Installing the systemd unit (disabled by default)...${NC}"
    local service_was_enabled=false
    if command -v systemctl >/dev/null 2>&1 && sudo systemctl is-enabled --quiet fmpp.service; then
        service_was_enabled=true
    fi
    if ! id -u fmppuser >/dev/null 2>&1; then
        sudo useradd --system --user-group --no-create-home --shell /usr/sbin/nologin --home-dir "$DATA_DIR" fmppuser || check_status "Creating the fmppuser service account"
    fi

    local unit_file
    unit_file=$(mktemp) || check_status "Creating temporary service unit"
    if [ "$BUILD_FROM_SOURCE" = true ] && [ -f "$SOURCE_DIR/sample/fmpp.service" ]; then
        cp "$SOURCE_DIR/sample/fmpp.service" "$unit_file" || check_status "Preparing service unit"
    else
        local service_ref="${RELEASE_TAG:-main}"
        curl --fail --location --silent --show-error \
            -o "$unit_file" "$RAW_BASE/$service_ref/sample/fmpp.service" || check_status "Downloading service unit"
    fi
    sudo install -m 0644 "$unit_file" /etc/systemd/system/fmpp.service || check_status "Installing systemd unit"
    rm -f "$unit_file"

    if command -v systemctl >/dev/null 2>&1 && sudo systemctl daemon-reload; then
        if sudo systemctl is-active --quiet fmpp.service; then
            sudo systemctl restart fmpp.service || check_status "Restarting the active FMPP service"
        fi
    else
        echo -e "${YELLOW}The unit is installed. Reload systemd with 'sudo systemctl daemon-reload' before enabling it.${NC}"
    fi
    if [ "$service_was_enabled" = true ]; then
        echo -e "${GREEN}Systemd unit updated; its existing enabled state was preserved.${NC}"
    else
        echo -e "${GREEN}Systemd unit installed and left disabled. Configure monitor_dir, then enable it with 'sudo systemctl enable --now fmpp.service'.${NC}"
    fi
}

remove_system_service() {
    if [ "$USE_SUDO" -ne 1 ]; then
        return
    fi
    sudo systemctl disable --now fmpp.service >/dev/null 2>&1 || true
    sudo rm -f /etc/systemd/system/fmpp.service
    if command -v systemctl >/dev/null 2>&1; then
        sudo systemctl daemon-reload >/dev/null 2>&1 || true
    fi
}

# Create a safe, editable config only when the user does not already have one.
ensure_default_config() {
    local config_file
    if [ "$USE_SUDO" -eq 1 ]; then
        config_file="$CONFIG_DIR/fmpp.conf"
        sudo mkdir -p "$CONFIG_DIR" "$DATA_DIR" || check_status "Creating FMPP config and data directories"
        if [ ! -f "$config_file" ]; then
            sudo tee "$config_file" > /dev/null <<EOF
# FMPP configuration. Set monitor_dir to the directory you want to monitor.
db_path=$DATA_DIR/fmpp.db
monitor_dir=
exclude=*.log,*.tmp,.git/*,build/*
interval=60
EOF
            sudo chmod 644 "$config_file" || check_status "Setting config permissions"
        fi
    else
        config_file="$HOME/.config/fmpp/fmpp.conf"
        mkdir -p "$(dirname "$config_file")" "$HOME/.local/share/fmpp" || check_status "Creating user config and data directories"
        if [ ! -f "$config_file" ]; then
            cat > "$config_file" <<EOF
# FMPP configuration. Set monitor_dir to the directory you want to monitor.
db_path=$HOME/.local/share/fmpp/fmpp.db
monitor_dir=
exclude=*.log,*.tmp,.git/*,build/*
interval=60
EOF
            chmod 600 "$config_file" || check_status "Setting config permissions"
        fi
    fi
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

    ensure_default_config
    install_system_service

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
        remove_system_service
        sudo rm -f "$INSTALL_DIR/fmpp" || check_status "Removing binary from $INSTALL_DIR"
        # Also check standard system location
        sudo rm -f "$INSTALL_PREFIX/bin/fmpp"
        if [ "$PURGE_DATA" = true ]; then
            sudo rm -rf "/etc/fmpp" "/var/lib/fmpp" || check_status "Removing FMPP config and data"
        else
            echo -e "${YELLOW}Keeping /etc/fmpp and /var/lib/fmpp. Use --purge to remove them.${NC}"
        fi
    else
        rm -f "$INSTALL_DIR/fmpp" || check_status "Removing binary from $INSTALL_DIR"
        if [ "$PURGE_DATA" = true ]; then
            rm -rf "$HOME/.config/fmpp" "$HOME/.local/share/fmpp"
        else
            echo -e "${YELLOW}Keeping $HOME/.config/fmpp and $HOME/.local/share/fmpp. Use --purge to remove them.${NC}"
        fi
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
