# Configuration Reference

FMPP uses an INI-style configuration file to set defaults for database location, monitoring directory, exclusion patterns, and polling interval.

## File Locations

| Installation Type | Config Path |
|-------------------|-------------|
| System-wide | `/etc/fmpp/fmpp.conf` |
| User-local | `~/.config/fmpp/fmpp.conf` |

Override the default path at any time with the `--config` flag:

```bash
fmpp --config /path/to/custom.conf scan /var/www
```

---

## Configuration File Format

```ini
# File Monitor ++ Configuration

# Path to the SQLite database file
db_path=/var/lib/fmpp/fmpp.db

# Default directory to monitor
monitor_dir=/var/www

# Comma-separated glob patterns to exclude
exclude=*.log,build/*,node_modules/*

# Monitoring interval in seconds
interval=60
```

---

## Settings Reference

### `db_path`

Path to the SQLite database file used to store file hashes and metadata.

| | |
|---|---|
| **Type** | File path (string) |
| **Default** | `fmpp.db` (current directory) |
| **System install** | `/var/lib/fmpp/fmpp.db` |
| **User install** | `~/.local/share/fmpp/fmpp.db` |

Can be overridden at runtime with `--db`:

```bash
fmpp --db /tmp/scan.db scan /var/www
```

---

### `monitor_dir`

Default directory used by the `monitor` command when no directory is specified on the command line.

| | |
|---|---|
| **Type** | Directory path (string) |
| **Default** | (empty — must be set or passed as argument) |
| **System install** | `/var/www` |
| **User install** | `~/Documents` |

```bash
# Uses monitor_dir from config
fmpp monitor

# Overrides monitor_dir
fmpp monitor /etc
```

---

### `exclude`

Comma-separated list of glob patterns. Files matching any pattern are excluded from scanning and monitoring.

| | |
|---|---|
| **Type** | Comma-separated glob patterns (string) |
| **Default** | (empty) |

Patterns are merged with any `--exclude` flags passed on the command line.

```ini
exclude=*.log,*.tmp,build/*,node_modules/*,.git/*
```

See [Command Reference](commands.md#exclude-patterns) for pattern syntax details.

---

### `interval`

Polling interval in seconds for the `monitor` command.

| | |
|---|---|
| **Type** | Integer (seconds) |
| **Default** | `60` |
| **Minimum** | `1` |

Can be overridden at runtime with `--interval`:

```bash
fmpp monitor --interval 30
```

---

## Priority Order

Settings are resolved in this order (highest priority first):

1. **CLI flags** (`--db`, `--exclude`, `--interval`)
2. **Custom config file** (`--config <file>`)
3. **Default config file** (`/etc/fmpp/fmpp.conf` or `~/.config/fmpp/fmpp.conf`)
4. **Built-in defaults**

---

## Comments and Blank Lines

Lines starting with `#` are treated as comments. Blank lines are ignored.

```ini
# This is a comment

db_path=/var/lib/fmpp/fmpp.db  # Inline comments are NOT supported
```
