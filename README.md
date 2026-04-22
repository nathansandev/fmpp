<div align="center">
  <a name="readme-top"></a>

  # 🗂️👀 FMPP - File Monitor ++

  ![C++](https://img.shields.io/badge/C++-17-blue?logo=c%2B%2B)
  ![License](https://img.shields.io/badge/License-GPL--3.0-green.svg)
  ![Platform](https://img.shields.io/badge/Platform-Linux-orange?logo=linux)
  ![Build](https://img.shields.io/badge/Build-CMake-blue?logo=cmake)

  ### A robust file integrity monitoring system built with modern C++

<p align="center">
  <a href="docs/commands.md"><strong>Commands</strong></a>
  ·
  <a href="docs/configuration.md"><strong>Configuration</strong></a>
  ·
  <a href="docs/service.md"><strong>Systemd Service</strong></a>
</p>
</div>

---

## 📖 Overview

**FMPP** (File Monitor ++) is a high-performance command-line tool designed for real-time file integrity monitoring. Leveraging SHA256 cryptographic hashing and SQLite for persistent storage, FMPP provides enterprise-grade file surveillance capabilities for Linux systems.

Built with **modern C++17**, FMPP combines the power of **OpenSSL** for cryptographic operations with **SQLite3** for efficient data management, delivering a lightweight yet powerful solution for tracking file system changes.

### Key Characteristics

- **Cryptographic Integrity** — SHA256-based file change detection via OpenSSL EVP
- **Persistent Storage** — SQLite3 database for audit-grade file metadata
- **Flexible Monitoring** — Real-time surveillance with configurable polling intervals
- **Pattern Matching** — Glob-based exclusion patterns for intelligent filtering
- **System Integration** — Native systemd service support for background operation
- **Cross-Distribution** — Compatible with Debian, Ubuntu, Fedora, Arch, and openSUSE

---

## 📋 Commands

| Command   | Description                                                  |
| --------- | ------------------------------------------------------------ |
| `init`    | Initialize the SQLite database for file tracking             |
| `scan`    | Deep directory traversal with SHA256 fingerprinting          |
| `monitor` | Continuous file surveillance with customizable intervals     |
| `check`   | Integrity verification against stored baselines              |
| `report`  | Comprehensive audit trail of all tracked file records        |
| `reset`   | Database reinitialization for fresh monitoring cycles        |
| `exclude` | Glob pattern matching (`*.log`, `build/*`, `node_modules/*`) |

---

## 🚀 Installation

### Quick Install (Recommended)

```bash
# System-wide
curl -sL https://github.com/nathansandev/fmpp/releases/latest/download/install.sh | bash -s -- install --system

# User-local
curl -sL https://github.com/nathansandev/fmpp/releases/latest/download/install.sh | bash -s -- install --user
```

### Build from Source

```bash
git clone https://github.com/nathansandev/fmpp.git
cd fmpp
./install.sh -b install --system
```

The build script detects your distribution and installs all required dependencies (`cmake`, `libssl-dev`, `libsqlite3-dev`) automatically.

### Manual Binary Download

Download the latest binary from the [releases page](https://github.com/nathansandev/fmpp/releases/latest), then:

```bash
chmod +x fmpp-*-linux-amd64
sudo mv fmpp-*-linux-amd64 /usr/local/bin/fmpp
```

### Verify

```bash
fmpp --version
```

---

## 📚 Usage

### Basic Syntax

```bash
fmpp [--config <config_file>] [--db <database_file>] <command> [options]
```

### Initialize Database

```bash
fmpp init
```

### Scan a Directory

```bash
fmpp scan /var/www --exclude "*.log" --exclude "build/*"
```

### Monitor Continuously

```bash
fmpp monitor /var/www --exclude "*.tmp" --interval 30
```

### Check Integrity

```bash
fmpp check /var/www
```

### View Report

```bash
fmpp report
```

### Reset Database

```bash
fmpp reset
```

### Configuration

FMPP uses an INI-style configuration file:

| Installation | Path                       |
| ------------ | -------------------------- |
| System-wide  | `/etc/fmpp/fmpp.conf`      |
| User-local   | `~/.config/fmpp/fmpp.conf` |

```ini
db_path=/var/lib/fmpp/fmpp.db
monitor_dir=/var/www
exclude=*.log,build/*,node_modules/*
interval=60
```

---

## 🏗️ Architecture

```
┌─────────────┐     ┌──────────────┐     ┌─────────────┐
│ FileScanner │────►│    Hasher    │────►│  Database   │
│ (traverse)  │     │  (SHA256)    │     │  (SQLite3)  │
└─────────────┘     └──────────────┘     └──────┬──────┘
                                                │
                    ┌──────────────┐            │
                    │    Alert     │◄───────────┘
                    │ (notify)     │
                    └──────────────┘
```

- **FileScanner** — Recursive directory traversal with glob-based exclusion
- **Hasher** — SHA256 computation via OpenSSL EVP API (32KB chunked reads)
- **Database** — SQLite3 storage layer with prepared statements
- **Alert** — Change notification on hash mismatch

---

## 🛠️ Systemd Service

Run FMPP as a background service for continuous monitoring:

```bash
# Install and enable
sudo cp sample/fmpp.service /usr/lib/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now fmpp.service

# Verify
sudo systemctl status fmpp.service

# View logs
journalctl -u fmpp.service -f
```

---

## 🗑️ Uninstallation

```bash
# Remove FMPP
./install.sh uninstall --system     # or --user

# Remove systemd service (if configured)
sudo systemctl stop fmpp.service
sudo systemctl disable fmpp.service
sudo rm /usr/lib/systemd/system/fmpp.service
sudo systemctl daemon-reload
```

---

## 📄 License

This project is licensed under the GPL-3.0 License — see the [LICENSE](LICENSE) file for details.
