# Configuration Reference

FMPP monitors directories by polling them for changes. The config file sets the directory to monitor, scan exclusions, polling interval, and the SQLite database path for file state and event history.

The database stores trusted SHA-256 values, the latest file observations, presence status, and change events. When a file changes, its trusted value stays the same until you approve the new content with `fmpp accept`. FMPP records deletions only after a full scan succeeds; excluded files are preserved. See the [command reference](commands.md) for details on `accept`, `history`, and `reset`.

## Config file discovery

When `--config` is not provided, FMPP uses the first existing file in this order:

1. `$XDG_CONFIG_HOME/fmpp/fmpp.conf`
2. `$HOME/.config/fmpp/fmpp.conf`
3. `/etc/fmpp/fmpp.conf`

The installer creates a user or system config if none exists. Use `--config <file>` to select a file explicitly. When you pass this option, FMPP reads that file instead of the discovered config; omitted settings use built-in defaults.

```bash
fmpp --config ./fmpp.conf scan ./site
```

## Format

```ini
# FMPP configuration
db_path=/var/lib/fmpp/fmpp.db
monitor_dir=
exclude=*.log,*.tmp,build/*,.git/*
interval=60
```

Blank lines and lines that begin with `#` after optional whitespace are ignored. Inline comments are not supported. FMPP trims whitespace around keys and values. Separate exclusion patterns with commas.

## Settings

### `db_path`

Path to the SQLite database file. The built-in default is `fmpp.db` in the current working directory. Installer-generated system configs use `/var/lib/fmpp/fmpp.db`; installer-generated user configs use `~/.local/share/fmpp/fmpp.db`. The parent directory must exist and be writable by the running user.

Override it for a command with `--db`:

```bash
fmpp --db ./fmpp.db scan ./site
```

### `monitor_dir`

Default directory used when `monitor` is run without a directory argument. The built-in default is empty, so set this value or pass a directory explicitly.

```ini
monitor_dir=/srv/www
```

### `exclude`

Comma-separated patterns used by `scan` and `monitor`. Command-line `--exclude` values are added to the configured patterns. Patterns match paths relative to the scan root: `*` matches any sequence, including `/`, and `?` matches one character. Other characters are matched literally.

```ini
exclude=*.log,*.tmp,build/*,.git/*
```

### `interval`

Polling interval for `monitor`, in seconds. The built-in default is `60`; values must be positive integers. `--interval` overrides this value for one monitor run.

```bash
fmpp monitor /srv/www --interval 30
```

## Precedence

- `--db` overrides `db_path`.
- CLI `--exclude` patterns are appended to configured exclusions.
- `--interval` overrides `interval` for `monitor`.
- An explicit `--config` file replaces the automatically discovered config.
- If no config file is selected, built-in defaults apply to missing settings.

## Example: user config

```ini
db_path=/home/alex/.local/share/fmpp/fmpp.db
monitor_dir=/home/alex/site
exclude=*.log,build/*,.git/*
interval=60
```
