# Architecture

System design, component overview, and data flow for FMPP developers.

## Technology Stack

| Layer | Technology | Purpose |
|-------|-----------|---------|
| Language | C++17 | Core implementation |
| Cryptography | OpenSSL (EVP API) | SHA-256 file hashing |
| Storage | SQLite3 | File state and change events |
| File system | `<filesystem>` (C++17) | Directory traversal |
| Build | CMake 3.16+ | Build system and version injection |
| Testing | Catch2 | Unit test framework |

## Source Structure

```
src/
├── Main.cpp             CLI entry point, command dispatch, and monitoring loop
├── Config.hpp           Config parsing and default config discovery
├── Database.hpp/cpp     SQLite schema, migrations, state, and event history
├── Hasher.hpp/cpp       SHA-256 hashing via OpenSSL EVP
├── FileScanner.hpp/cpp  Directory traversal and glob-based exclusions
├── Alert.hpp/cpp        Change notification output
└── Time.hpp             UTC timestamp formatting
```

## Components

### `Main`

Parses global options, loads configuration, dispatches commands, and coordinates scanning. Scans only complete their deletion check after traversal and hashing finish successfully.

### `Database`

SQLite stores trusted baselines, latest observations, presence status, scan runs, scan roots, and file events. The `files` table includes a trusted `hash`, latest `observed_hash`, `last_modified`, `present`, and `last_seen_scan`. Existing databases with the older `files` schema are migrated when initialized.

The `file_events` table records `tracked`, `added`, `modified`, `deleted`, `reappeared`, and `baseline_accepted` transitions with UTC timestamps and hashes where available. Prepared statements bind values so file paths are treated as data.

Key operations:

- `beginScan()` and `observeFile()` record a scan and observed state without silently replacing trusted baselines.
- `completeScan()` commits a successful scan and marks unseen tracked paths under that root as deleted.
- Excluded tracked paths are marked as seen, so changing exclusions does not create false deletion events.
- `acceptFile()` explicitly promotes the observed hash to the trusted baseline.
- `getEvents()` returns newest-first history, optionally filtered by path.
- `reset()` clears file state, scan state, and history.

### `Hasher`

Reads regular files in chunks through OpenSSL's EVP API and produces a lowercase hexadecimal SHA-256 digest.

### `FileScanner`

Traverses regular files recursively and evaluates glob-style exclusions relative to the scan root. It returns both included and excluded paths so the database can avoid treating excluded tracked paths as deleted.

### `Alert`

Prints a notification when the scan observes a tracked state transition. The event is also retained in SQLite history.

## Data Flow

```
CLI Input
  ├─ init ─────────────── initialize/migrate SQLite schema
  ├─ scan <dir> ───────── begin run → traverse and hash → record observations
  │                                             ↓
  │                          successful traversal? ─ yes → mark unseen paths deleted
  │                                             └── no  → leave run incomplete
  ├─ monitor <dir> ────── repeat scan and wait for configured interval
  ├─ check <path> ─────── compare current content with trusted baseline
  ├─ accept <path> ────── promote latest observed hash to trusted baseline
  ├─ report ───────────── show present/deleted state and trusted/observed hashes
  ├─ history [path] ──── show newest-first events
  └─ reset ───────────── clear file state and history
```

## History and operational limits

History is stored in the same local SQLite database as file state. It has no automatic retention policy and is not tamper-evident. Treat it as useful operational history, not as a secure audit log. Deletions are inferred only after a successful full scan; inaccessible or interrupted scans do not mark unseen paths deleted.

See the [build guide](build.md) for dependencies, version metadata, and release packaging.
