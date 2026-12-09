# Build Guide

FMPP uses CMake and requires CMake 3.16 or newer, a C++17-capable compiler, OpenSSL development files, and SQLite 3.24 or newer development files.

## Build and test

Clone with the Catch2 submodule, then configure and build:

```bash
git clone --recurse-submodules https://github.com/nathansandev/fmpp.git
cd fmpp
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

If the submodule was not cloned, initialize it with `git submodule update --init --recursive`. Set `-DBUILD_TESTS=OFF` to build only the application.

## Dependencies

| Dependency | Debian/Ubuntu package | Fedora package | Arch package |
| --- | --- | --- | --- |
| CMake 3.16+ | `cmake` | `cmake` | `cmake` |
| C++17 compiler | `build-essential` | `gcc-c++` | `base-devel` |
| OpenSSL development files | `libssl-dev` | `openssl-devel` | `openssl` |
| SQLite 3.24+ development files | `libsqlite3-dev` | `sqlite-devel` | `sqlite` |
| Catch2 v3 (tests) | `external/Catch2` submodule | `external/Catch2` submodule | `external/Catch2` submodule |

The installer can install distribution packages for supported Linux distributions. The compiler and CMake versions from the distribution must meet the requirements above.

## Build options and targets

```bash
# Debug build
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug

# Build without Catch2 tests
cmake -S . -B build-app -DBUILD_TESTS=OFF
cmake --build build-app

# Run FMPP's version command
cmake --build build --target run

# Print version metadata
cmake --build build --target version
```

Additional targets include `debug`, `release_build`, `release`, `run_tests`, and `distclean`. `ctest --test-dir build --output-on-failure` is the recommended test command.

## Install

```bash
sudo cmake --install build
```

The executable uses CMake's install bindir. The system config is installed under `/etc/fmpp` by default. Override that path at configure time with `-DFMPP_SYSCONFDIR=/path`. The system config's default database is `/var/lib/fmpp/fmpp.db`; create that directory with suitable permissions before running the executable directly. The sample systemd unit creates it through `StateDirectory=fmpp`.

Set `-DCMAKE_INSTALL_PREFIX=/opt/fmpp` to change the executable prefix. This does not change the system configuration directory unless `FMPP_SYSCONFDIR` is also set.

## Versioning and release artifacts

CMake derives version metadata from Git tags at configure time:

| Git state | Version form |
| --- | --- |
| Exact version tag | `vMAJOR.MINOR.PATCH` |
| Commits after a version tag | `vMAJOR.MINOR.PATCH-dev+COUNT.SHA` |
| No version tags | `v0.0.0-dev+COUNT.SHA` |
| No Git metadata | `v0.0.0` |

The binary reports its embedded version, commit, and build date with `fmpp --version`. `scripts/generate_version.sh` remains available for generating the legacy `build/version.h` and `build/version.txt` files.

The release workflow publishes a Linux x86_64 binary, installer, and SHA-256 checksums. Create local release artifacts with:

```bash
cmake --build build --target release
```

The artifacts are written under `build/release/`.
