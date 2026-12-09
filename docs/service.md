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

## Enable and start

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

Use the same system configuration and service account when reviewing its event history:

```bash
sudo -u fmppuser /usr/local/bin/fmpp --config /etc/fmpp/fmpp.conf history
```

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
```

The manual steps above preserve the configuration and database.
