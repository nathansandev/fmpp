# Systemd Service Guide

FMPP includes [a sample system service](../sample/fmpp.service) for continuously monitoring a configured directory. A system-mode installation installs the unit and creates its service account, but leaves the unit disabled. User-mode installs do not install a system service.

## Configure the monitoring target and access

Edit `/etc/fmpp/fmpp.conf` and set `monitor_dir` to the directory to monitor. The service account must be able to traverse the directory and read its files. For example:

```ini
db_path=/var/lib/fmpp/fmpp.db
monitor_dir=/srv/www
exclude=*.log,*.tmp,.git/*,build/*
interval=60
```

The installer creates the `fmppuser` account. The sample unit uses systemd's `StateDirectory=fmpp` to create `/var/lib/fmpp` with ownership assigned to that account.

## Install and start

The system installer places the unit at `/etc/systemd/system/fmpp.service` and reloads systemd. After configuring `monitor_dir` and directory permissions, enable the service:

```bash
sudo systemctl daemon-reload
sudo systemctl enable --now fmpp.service
sudo systemctl status fmpp.service
```

Follow logs with:

```bash
journalctl -u fmpp.service -f
```

The service polls the configured directory at the selected interval and records detected additions, modifications, deletions, and reappearances in SQLite event history. Review a modification with `check` or `history`; then run `fmpp accept <path>` to approve the observed content. Deletions are recorded only after a scan completes successfully. The history is local operational history and is not tamper-evident.

## Service unit

The sample unit runs the installed binary as `fmppuser` and uses `/var/lib/fmpp` for its working directory and database state:

```ini
[Unit]
Description=File Monitoring and Protection Service
After=local-fs.target

[Service]
ExecStart=/usr/local/bin/fmpp --config /etc/fmpp/fmpp.conf monitor
Restart=on-failure
User=fmppuser
Group=fmppuser
WorkingDirectory=/var/lib/fmpp
StateDirectory=fmpp
StateDirectoryMode=0750

[Install]
WantedBy=multi-user.target
```

If FMPP is installed outside `/usr/local/bin`, update `ExecStart` to the installed binary path. If the selected monitoring directory is restricted, grant the service account read and directory traversal access only where needed.

## Manage the service

```bash
sudo systemctl start fmpp.service
sudo systemctl stop fmpp.service
sudo systemctl restart fmpp.service
sudo systemctl disable fmpp.service
sudo systemctl is-active fmpp.service
```

After editing the unit file, reload systemd and restart the service:

```bash
sudo systemctl daemon-reload
sudo systemctl restart fmpp.service
```

## Remove the service

`install.sh uninstall --system` disables and removes the unit while preserving configuration and monitoring data. To remove a unit installed manually or by another method, run:

```bash
sudo systemctl disable --now fmpp.service
sudo rm /etc/systemd/system/fmpp.service
sudo systemctl daemon-reload
sudo systemctl reset-failed
```

Removing the unit does not remove the config or database. Use `fmpp reset` if you want to delete stored file records and event history; that command permanently clears all monitoring state.
