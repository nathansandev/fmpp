# Systemd Service — Developer Reference

Technical details about the FMPP systemd service file and its integration with the build system.

For user-facing setup instructions, see [docs/service.md](../../docs/service.md).

## Service File

The sample service file is at `sample/fmpp.service` and is installed manually by the user or via the install script.

```ini
[Unit]
Description=File Monitoring and Protection Service
After=network.target

[Service]
ExecStart=/usr/local/bin/fmpp --config /etc/fmpp/fmpp.conf monitor
Restart=always
User=fmppuser
Group=fmppuser
WorkingDirectory=/var/lib/fmpp
RuntimeDirectory=fmpp
StateDirectory=fmpp

[Install]
WantedBy=multi-user.target
```

### Key Directives

| Directive | Value | Notes |
|-----------|-------|-------|
| `ExecStart` | `fmpp --config /etc/fmpp/fmpp.conf monitor` | Uses system config, runs `monitor` command |
| `Restart` | `always` | Auto-restart on failure or crash |
| `User/Group` | `fmppuser` | Dedicated unprivileged system user |
| `WorkingDirectory` | `/var/lib/fmpp` | Database and runtime data location |

## Template Unit

A template unit (`fmpp@.service`) allows per-user instances:

```ini
[Service]
User=%i
ExecStart=/home/%i/.local/bin/fmpp monitor
```

Started with `systemctl start fmpp@username`.

## Integration with Install Script

The `install.sh` script:

- Creates `/etc/fmpp/fmpp.conf` (system) or `~/.config/fmpp/fmpp.conf` (user) with defaults
- Creates `/var/lib/fmpp/` (system) or `~/.local/share/fmpp/` (user) for database storage
- Does not install the systemd service file automatically — users do this manually

## File Paths Summary

| Resource | System Install | User Install |
|----------|---------------|-------------|
| Binary | `/usr/local/bin/fmpp` | `~/.local/bin/fmpp` |
| Config | `/etc/fmpp/fmpp.conf` | `~/.config/fmpp/fmpp.conf` |
| Database | `/var/lib/fmpp/fmpp.db` | `~/.local/share/fmpp/fmpp.db` |
| Service | `/usr/lib/systemd/system/fmpp.service` | Template unit or user unit |
