# Build Guide

Building FMPP from source using CMake.

## Quick Start

```bash
git clone https://github.com/nathansandev/fmpp.git
cd fmpp
mkdir build && cd build
cmake ..
make
```

## Prerequisites

| Dependency | Debian/Ubuntu | Fedora | Arch |
|-----------|---------------|--------|------|
| CMake 3.30+ | `cmake` | `cmake` | `cmake` |
| C++23 compiler | `build-essential` | `gcc-c++` | `base-devel` |
| OpenSSL dev | `libssl-dev` | `openssl-devel` | `openssl` |
| SQLite3 dev | `libsqlite3-dev` | `sqlite-devel` | `sqlite` |

The install script handles dependency installation automatically. See the README for details.

## Build Targets

All commands run from the `build/` directory:

| Target | Command | Description |
|--------|---------|-------------|
| Build | `make` | Compile the `fmpp` binary |
| Run | `make run` | Build and print version info |
| Version | `make version` | Display version from git tags |
| Clean | `make clean` | Remove build artifacts |
| Distclean | `make distclean` | Remove entire build directory |
| Release | `make release` | Create versioned release artifacts |
| Install | `make install` | Install to `/usr/local/bin` (requires sudo) |
| Tests | `ctest` | Run the Catch2 test suite |

## Build Variants

```bash
# Release (default, optimized)
cmake -DCMAKE_BUILD_TYPE=Release ..

# Debug (symbols, no optimization)
cmake -DCMAKE_BUILD_TYPE=Debug ..
```

## Custom Install Prefix

```bash
cmake -DCMAKE_INSTALL_PREFIX=/opt/fmpp ..
make install
```

## Disabling Tests

```bash
cmake -DBUILD_TESTS=OFF ..
make
```

Tests require the Catch2 submodule. Initialize it with:

```bash
git submodule update --init --recursive
```

---

## Version System

All versions are derived from git tags at configure time via CMake functions in `CMakeLists.txt`. The helper script `scripts/generate_version.sh` produces `build/version.txt` for runtime fallback.

| Git State | Version Format | Example |
|-----------|---------------|---------|
| On exact tag | `vMAJOR.MINOR.PATCH` | `v1.2.3` |
| After tag | `vMAJOR.MINOR.PATCH-dev+COUNT.SHA` | `v1.2.3-dev+5.be9c881` |
| No tags | `v0.0.0-dev+COUNT.SHA` | `v0.0.0-dev+19.be9c881` |
| No git repo | `v0.0.0` | `v0.0.0` |

Version information is injected as compile definitions and reported by `fmpp --version`.

---

## Release Artifacts

Running `make release` produces versioned files in `build/release/`:

| File | Format |
|------|--------|
| Binary | `fmpp-{VERSION}-{PLATFORM}-{ARCH}` |
| Installer | `fmpp-{VERSION}-install.sh` |
| Checksums | `fmpp-{VERSION}-SHA256SUMS` |

Alternatively, use the standalone script:

```bash
bash scripts/create_release.sh
```

---

## Directory Layout

```
fmpp/
├── CMakeLists.txt              Build configuration
├── src/                        Application source
├── tests/                      Catch2 test suite
├── scripts/
│   ├── generate_version.sh     Version extraction from git
│   └── create_release.sh       Release artifact creation
├── sample/                     Sample systemd service
├── external/                   Catch2 submodule
├── docs/                       User documentation
├── dev/docs/                   Developer documentation
├── install.sh                  Unified install/uninstall script
├── fmpp.conf                   Default configuration
└── build/                      Build output (gitignored)
    ├── fmpp                    Compiled binary
    ├── version.txt             Version metadata
    └── release/                Release artifacts
```
