<div align="center">

# FMPP - File Monitor ++

![C++](https://img.shields.io/badge/C++-17-blue?logo=c%2B%2B)
![License](https://img.shields.io/badge/License-GPL--3.0-green.svg)
![Platform](https://img.shields.io/badge/Platform-Linux-orange?logo=linux)
![Build](https://img.shields.io/badge/Build-CMake-blue?logo=cmake)

**A Linux file monitoring tool that detects changes and deletions, keeps an event history, and helps you review unexpected changes.**

[Commands](docs/commands.md) · [Configuration](docs/configuration.md) · [Systemd service](docs/service.md)

</div>

## What it does

FMPP monitors selected directories by scanning them at a configurable interval. It detects modifications, new files, deletions, and files that reappear. Each scan compares file contents using SHA-256 hashes and stores the latest observations alongside trusted values in a local SQLite database.

Review events with `history`, inspect file status with `report` or `check`, and use `accept` after reviewing a modification. FMPP keeps the existing trusted value until you approve the observed change. A deletion is recorded only after a full scan completes successfully; excluded files are not reported as deleted.

FMPP stores event history in the same local database as monitoring state. It does not automatically prune events, and the history is not tamper-evident.

## Features

- Polling-based monitoring of configured directories
- Detection of file modifications, additions, deletions, and reappearances
- Per-file event history with UTC timestamps
- SHA-256 integrity checks, with explicit review and acceptance of changes
- Recursive directory scans with configurable `*` and `?` exclusion patterns
- SQLite storage for monitoring state and event history
- Optional systemd service for background monitoring

## Requirements

- Linux
- CMake 3.16 or newer
- A C++17-capable compiler
- OpenSSL development headers and libraries
- SQLite 3.24 or newer, with development headers and libraries
- Catch2 v3 submodule for the test suite

Prebuilt releases target Linux x86_64.

## Install

Install the latest prebuilt binary for Linux x86_64 with the repository installer:

```bash
curl --fail --location --show-error https://raw.githubusercontent.com/nathansandev/fmpp/main/install.sh \
  | bash -s -- install --user
```

Use `--system` for a system-wide installation. It creates a config if one does not exist and installs the systemd unit in a disabled state. Configure `monitor_dir` before enabling the service. The user-local install creates a config but does not install a system service.

Build and install from a checkout:

```bash
git clone --recurse-submodules https://github.com/nathansandev/fmpp.git
cd fmpp
./install.sh --build install --user
```

The installer can install build dependencies on Debian/Ubuntu, Fedora, Arch, and openSUSE. Prebuilt installation also requires `curl`, `python3`, and `sha256sum`. To build manually, see [dev/docs/build.md](dev/docs/build.md).

## Quick start

Create a sample directory and run an initial scan to start monitoring its files:

```bash
mkdir -p example
printf '<h1>Welcome to the example site</h1>\n' > example/index.html
fmpp --db ./fmpp.db scan ./example --exclude '*.log' --exclude 'build/*'
fmpp --db ./fmpp.db report
fmpp --db ./fmpp.db history
```

Start continuous monitoring in one terminal, using the same exclusions as the initial scan:

```bash
fmpp --db ./fmpp.db monitor ./example --interval 5 --exclude '*.log' --exclude 'build/*'
```

In another terminal, change the tracked file. FMPP reports the change and records it in the event history. Stop monitoring with `Ctrl+C`, then review and accept the change:

```bash
printf '<h1>The example site has been updated</h1>\n' > example/index.html
fmpp --db ./fmpp.db history ./example/index.html
fmpp --db ./fmpp.db check ./example/index.html
fmpp --db ./fmpp.db accept ./example/index.html
```

## Commands

| Command | Purpose |
| --- | --- |
| `init` | Initialize the database schema. Other commands create it when needed. |
| `scan <directory>` | Scan a directory and record detected file changes and deletions. |
| `monitor [directory]` | Continuously scan a directory at the configured interval. |
| `check <path>` | Check whether a file or files in a directory have changed. |
| `accept <path>` | Approve a reviewed change for tracked files. |
| `report` | Show tracked file status and trusted and observed hashes. |
| `history [file]` | Review recorded monitoring events, optionally for one file. |
| `reset` | Delete all file records and event history. |

See the [command reference](docs/commands.md) for options, behavior, and examples.

## Configuration

FMPP reads the first existing default config in this order:

1. `$XDG_CONFIG_HOME/fmpp/fmpp.conf`
2. `$HOME/.config/fmpp/fmpp.conf`
3. `/etc/fmpp/fmpp.conf`

Use `--config <file>` to select a config file explicitly. A config file can set the database, default monitoring directory, exclusions, and interval:

```ini
db_path=./fmpp.db
monitor_dir=./example
exclude=*.log,build/*,.git/*
interval=60
```

The built-in interval is 60 seconds. Command-line `--db` overrides the configured database path; `--exclude` patterns are added to configured exclusions; `--interval` overrides the interval for `monitor`. See the [configuration reference](docs/configuration.md) for details.

## Build and test

```bash
git submodule update --init --recursive
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

To install the binary and system config with CMake, use `sudo cmake --install build`. The system config is installed under `/etc/fmpp`; create `/var/lib/fmpp` with suitable permissions before using its default database path outside systemd. Direct CMake installation does not install the systemd unit; use `./install.sh --build install --system` for a system install that includes the disabled unit. For build targets, see the [build guide](dev/docs/build.md).

## Releases

Pushing a stable `vMAJOR.MINOR.PATCH` tag runs the release workflow. It tests the tagged commit and publishes one Linux x86_64 binary asset named `fmpp`; the SHA-256 digest appears in the release notes. The installer script stays in the repository and downloads the binary from the latest release.

## Run with systemd

The system installer includes the unit at [sample/fmpp.service](sample/fmpp.service) and leaves it disabled. Configure the monitoring directory and service account permissions, then enable it if needed. Follow the [systemd service guide](docs/service.md).

## Uninstall

Remove the executable while keeping the config and stored database:

```bash
./install.sh uninstall --user
```

Use `--system` for a system installation. System uninstall also stops and removes the service unit. Add `--purge` only if you also want to permanently remove FMPP's config and stored data.
