# Architecture

System design, component overview, and data flow for FMPP developers.

## Technology Stack

| Layer | Technology | Purpose |
|-------|-----------|---------|
| Language | C++23 | Core implementation |
| Cryptography | OpenSSL (EVP API) | SHA256 file hashing |
| Storage | SQLite3 | Persistent metadata |
| File System | `<filesystem>` (C++17) | Directory traversal |
| Build | CMake 3.30+ | Build system and version injection |
| Testing | Catch2 | Unit test framework |

---

## Source Structure

```
src/
├── Main.cpp          CLI entry point, argument parsing, command dispatch
├── Database.hpp/cpp  SQLite3 wrapper for file record storage
├── Hasher.hpp/cpp    SHA256 hash computation via OpenSSL EVP
├── FileScanner.hpp/cpp  Directory traversal and glob-based exclusion
└── Alert.hpp/cpp     Change notification output
```

---

## Component Overview

### `Main`

Entry point and orchestrator. Responsibilities:

- Parses CLI arguments (`--help`, `--version`, `--config`, `--db`, commands)
- Loads configuration from INI-style file
- Dispatches to the appropriate command handler
- Manages the monitoring loop for the `monitor` command

### `Database`

SQLite3 abstraction layer. Manages a single `files` table:

```sql
CREATE TABLE IF NOT EXISTS files (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    path TEXT UNIQUE,
    hash TEXT,
    last_modified TEXT
);
```

Operations:
- `init()` — Create the schema if it does not exist
- `insertOrUpdateFile()` — Upsert a file record (hash + last modified)
- `fileExists()` — Look up a file and return its stored hash
- `getAllRecords()` — Retrieve all records for reporting
- `reset()` — Drop and recreate the table

### `Hasher`

Static utility wrapping the OpenSSL EVP API. Reads files in 32KB chunks and produces a lowercase hex-encoded SHA256 digest.

### `FileScanner`

Recursive directory iterator that converts glob exclusion patterns (`*.log`, `build/*`) into regexes and filters files relative to the scan root.

### `Alert`

Simple stdout notification emitted when a hash mismatch is detected during a scan. Outputs:

```
ALERT: File changed -> /path/to/file
```

---

## Data Flow

```
CLI Input
  │
  ├─ init ────────────────── Database.init()
  │
  ├─ scan <dir> ───── FileScanner.scanDirectory(dir, excludes)
  │                      │
  │                      ├── for each file:
  │                      │     Hasher.computeSHA256(file)
  │                      │     Database.fileExists(path) ──► compare hashes
  │                      │       ├── new file ──► Database.insertOrUpdateFile()
  │                      │       └── changed ──► Alert.notifyChange()
  │                      │                         Database.insertOrUpdateFile()
  │                      │       └── unchanged ─► skip
  │                      │
  │                      └── print summary
  │
  ├─ monitor <dir> ──── loop { scan <dir>; sleep(interval) }
  │
  ├─ check <path> ──── for each file in path:
  │                      Hasher.computeSHA256(file)
  │                      Database.fileExists(path) ──► compare
  │
  ├─ report ──────────── Database.getAllRecords() ──► print table
  │
  └─ reset ────────────── Database.reset()
```

---

## Version System

Versions are derived from git tags at build time via CMake functions:

| State | Format | Example |
|-------|--------|---------|
| Exact tag | `vMAJOR.MINOR.PATCH` | `v1.2.3` |
| After tag | `vMAJOR.MINOR.PATCH-dev+COUNT.SHA` | `v1.2.3-dev+5.be9c881` |
| No tags | `v0.0.0-dev+COUNT.SHA` | `v0.0.0-dev+19.be9c881` |
| No git repo | `v0.0.0` | `v0.0.0` |

The version string, commit SHA, and build date are injected as compile definitions (`FMPP_VERSION_STRING`, `FMPP_VERSION_COMMIT`, `FMPP_VERSION_BUILD_DATE`) and reported by `fmpp --version`.

---

## Build Artifacts

Release builds produce versioned artifacts in `build/release/`:

| File | Naming Convention |
|------|-------------------|
| Binary | `fmpp-{VERSION}-linux-amd64` |
| Installer | `fmpp-{VERSION}-install.sh` |
| Checksums | `fmpp-{VERSION}-SHA256SUMS` |

---

## Dependencies

| Library | Purpose | Package (Debian) |
|---------|---------|-------------------|
| OpenSSL | SHA256 hashing | `libssl-dev` |
| SQLite3 | Embedded database | `libsqlite3-dev` |
| Catch2 | Test framework (submodule) | `external/Catch2` |

---

## Project Layout

```
fmpp/
├── src/                 Application source code
├── tests/               Catch2 test suite
├── scripts/             Version generation and release scripts
├── sample/              Sample systemd service file
├── external/            Third-party submodules (Catch2)
├── docs/                User documentation
├── dev/docs/            Developer documentation
├── dev/plans/           Implementation plans and task tracking
├── build/               Build output (gitignored)
├── CMakeLists.txt       Build configuration
├── install.sh           Unified install/uninstall script
├── fmpp.conf            Default configuration file
└── LICENSE              GPL-3.0
```
