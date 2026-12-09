# Systemd Service — Developer Reference

The user-facing setup guide is [docs/service.md](../../docs/service.md).

## Unit lifecycle

The sample unit at `sample/fmpp.service` runs:

```ini
ExecStart=/usr/local/bin/fmpp --config /etc/fmpp/fmpp.conf monitor
Restart=on-failure
User=fmppuser
Group=fmppuser
WorkingDirectory=/var/lib/fmpp
StateDirectory=fmpp
StateDirectoryMode=0750
```

Systemd creates `/var/lib/fmpp` and assigns it to the configured service account before starting the process. The monitoring directory is configured in `/etc/fmpp/fmpp.conf` and must be readable and traversable by that account. The unit does not configure a reload signal because the application does not implement reload handling.

The system-mode `install.sh` installer creates the `fmppuser` service account, installs the unit under `/etc/systemd/system/fmpp.service`, and reloads systemd. It does not enable the service. Configure `monitor_dir` and permissions before running `sudo systemctl enable --now fmpp.service`. User-mode installs do not install a system service. Direct CMake installation remains a lower-level path and does not install the service unit.

## Installer paths

| Resource | System install | User install |
| --- | --- | --- |
| Binary | `/usr/local/bin/fmpp` | `~/.local/bin/fmpp` |
| Config | `/etc/fmpp/fmpp.conf` | `~/.config/fmpp/fmpp.conf` |
| Database | `/var/lib/fmpp/fmpp.db` | `~/.local/share/fmpp/fmpp.db` |

Uninstalling keeps configuration and stored data by default. `install.sh uninstall --system --purge` removes the system config and database; `--user --purge` removes the user config and data.
