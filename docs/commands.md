# Command Reference

Complete reference for FMPP's directory monitoring commands, options, and flags.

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

Initialize the SQLite database used to store monitored file state and event history.

```bash
fmpp init
fmpp --db /path/to/custom.db init
```

`scan`, `monitor`, `check`, `accept`, `report`, and `history` create or migrate the database schema when needed. Use `init` to initialize it explicitly.

---

### `scan`

Scan a directory and compare regular files with their recorded state. FMPP records additions, modifications, deletions, and reappearances in its event history. A modified file keeps its trusted value until you review and accept the observed content with `accept`.

A deletion is recorded only after the entire scan completes successfully. Excluded files are treated as seen, so adding an exclusion does not mark a tracked file as deleted. If filesystem access fails partway through a scan, FMPP reports an error and does not infer deletions from that incomplete scan.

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

Patterns use glob syntax against paths relative to the scan root. `*` matches any sequence of characters, including `/`; `?` matches one character. Other characters are matched literally.

| Pattern | Matches |
|---------|---------|
| `*.log` | Any file ending in `.log` |
| `build/*` | Anything inside a `build/` directory |
| `node_modules/*` | Anything inside `node_modules/` |
| `.git/*` | Anything inside `.git/` |

---

### `monitor`

Continuously monitor a directory by scanning it at a fixed polling interval. FMPP prints alerts and records detected state transitions. A detected modification does not replace the trusted value automatically. Monitoring is polling-based rather than event-driven.

```bash
fmpp monitor [directory] [--exclude <pattern>]... [--interval <seconds>]
```

| Argument | Required | Description |
|----------|----------|-------------|
| `[directory]` | No | Path to monitor (falls back to `monitor_dir` in config) |
| `--exclude <pattern>` | No | Glob pattern to exclude (can be repeated) |
| `--interval <seconds>` | No | Polling interval in seconds (default: `60`; values below 1 are rejected) |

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

Inspect a file or regular files under a directory against their trusted values. Reports whether each file is unchanged, changed, or not monitored. A path already recorded as deleted is reported as deleted; other missing paths and filesystem errors are reported as errors.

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
File deleted: /var/www/removed.html
```

---

### `accept`

Approve the current content of tracked files after reviewing a detected modification. The event history records a `baseline_accepted` event when the hash changes. For a directory, configured exclusions are skipped and untracked files are ignored.

```bash
fmpp accept /var/www/config.php
fmpp accept /var/www
```

Use this after reviewing a modification reported by `check` or `history`. `accept` does not create baselines for untracked files; use `scan` first.

---

### `report`

Display each tracked path, whether it is present or deleted, its trusted and latest observed hashes, and its last-modified time. Deleted files remain listed so their status is visible.

```bash
fmpp report
```

---

### `history`

Show recorded events, newest first. Event types include `tracked` (first baseline), `added`, `modified`, `deleted`, `reappeared`, and `baseline_accepted`. The optional path filters history to one file.

```bash
fmpp history
fmpp history /var/www/config.php
```

Events include UTC timestamps and previous/current hashes when those values are available. History is stored in the same SQLite database and is not tamper-evident.

---

### `reset`

Delete all file records and event history, then reinitialize the schema. Use this to start a fresh monitoring cycle.

```bash
fmpp reset
```

This operation is irreversible. It deletes all recorded file state and event history without asking for confirmation.
