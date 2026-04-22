# Command Reference

Complete reference for all FMPP CLI commands, options, and flags.

## Syntax

```
fmpp [--config <file>] [--db <file>] <command> [options]
```

## Global Options

| Option | Description |
|--------|-------------|
| `--help` | Display help message and exit |
| `--version` | Display version information and exit |
| `--config <file>` | Override the default config file path |
| `--db <file>` | Override the database path from config |

---

## Commands

### `init`

Initialize a new monitoring database. Creates the schema required for scanning and tracking files.

```bash
fmpp init
fmpp --db /path/to/custom.db init
```

This must be run before `scan`, `monitor`, or `check`. FMPP auto-initializes the database on first use, but running `init` explicitly verifies the schema is ready.

---

### `scan`

Scan a directory, compute SHA256 hashes for every file, and store the results in the database. Files already tracked are updated if their hash has changed.

```bash
fmpp scan <directory> [--exclude <pattern>]...
```

| Argument | Required | Description |
|----------|----------|-------------|
| `<directory>` | Yes | Path to the directory to scan |
| `--exclude <pattern>` | No | Glob pattern to exclude (can be repeated) |

#### Examples

```bash
# Scan a directory
fmpp scan /var/www

# Scan with exclusions
fmpp scan /var/www --exclude "*.log" --exclude "build/*"

# Scan with a custom database
fmpp --db /tmp/audit.db scan /home/user/project
```

#### Exclude Patterns

Patterns use simple glob matching:

| Pattern | Matches |
|---------|---------|
| `*.log` | Any file ending in `.log` |
| `build/*` | Anything inside a `build/` directory |
| `node_modules/*` | Anything inside `node_modules/` |
| `.git/*` | Anything inside `.git/` |

---

### `monitor`

Continuously scan a directory at a fixed interval. Detects and reports file changes in real time.

```bash
fmpp monitor [directory] [--exclude <pattern>]... [--interval <seconds>]
```

| Argument | Required | Description |
|----------|----------|-------------|
| `[directory]` | No | Path to monitor (falls back to `monitor_dir` in config) |
| `--exclude <pattern>` | No | Glob pattern to exclude (can be repeated) |
| `--interval <seconds>` | No | Polling interval in seconds (default: `60`) |

If no directory is provided, FMPP uses the `monitor_dir` value from the config file.

#### Examples

```bash
# Monitor with defaults (60-second interval)
fmpp monitor /var/www

# Monitor with 30-second interval and exclusions
fmpp monitor /var/www --interval 30 --exclude "*.tmp"

# Monitor using the config file's monitor_dir
fmpp monitor
```

Press `Ctrl+C` to stop monitoring. For persistent background monitoring, use the [systemd service](service.md).

---

### `check`

Verify the integrity of a file or directory against stored hashes. Reports whether each file is unchanged, changed, or not tracked.

```bash
fmpp check <file_or_directory>
```

| Argument | Required | Description |
|----------|----------|-------------|
| `<file_or_directory>` | Yes | Path to check |

#### Examples

```bash
# Check a single file
fmpp check /var/www/index.html

# Check an entire directory recursively
fmpp check /var/www
```

#### Output

```
File unchanged: /var/www/index.html
File changed: /var/www/config.php
File not monitored: /var/www/newfile.txt
```

---

### `report`

Display all tracked file records stored in the database. Shows the file path, SHA256 hash, and last modified timestamp.

```bash
fmpp report
```

#### Output

```
Current file records:
Path: /var/www/index.html
Hash: a3f2b8c9d4e5f6...
Last Modified: Mon Jan  1 12:00:00 2026
----------------------------------------
```

---

### `reset`

Drop all records from the database and reinitialize the schema. Use this to start a fresh monitoring cycle.

```bash
fmpp reset
```

This operation is irreversible. All stored hashes and file records are deleted.
