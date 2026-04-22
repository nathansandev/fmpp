# Systemd Service Guide

Run FMPP as a background systemd service for continuous, unattended file integrity monitoring.

## Quick Start

```bash
# 1. Install the service file
sudo cp sample/fmpp.service /usr/lib/systemd/system/

# 2. Reload systemd
sudo systemctl daemon-reload

# 3. Enable and start
sudo systemctl enable --now fmpp.service

# 4. Verify
sudo systemctl status fmpp.service
```

---

## Service File

FMPP ships a sample service file at `sample/fmpp.service`:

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

---

## Prerequisites

### Dedicated Service User

Create a system user for FMPP to run with minimal privileges:

```bash
sudo useradd -r -s /bin/false -d /var/lib/fmpp fmppuser
sudo chown fmppuser:fmppuser /var/lib/fmpp
```

### Config and Database

Ensure the config file and database directory are accessible:

```bash
# Verify config exists
cat /etc/fmpp/fmpp.conf

# Ensure data directory is writable
sudo mkdir -p /var/lib/fmpp
sudo chown fmppuser:fmppuser /var/lib/fmpp
```

Review the config file and adjust `monitor_dir`, `exclude`, and `interval` as needed. See the [Configuration Reference](configuration.md) for all available settings.

---

## Customizing the Service

### Monitor a Specific Directory

Edit the `ExecStart` line:

```ini
[Service]
ExecStart=/usr/local/bin/fmpp monitor /var/www --interval 30
```

### Use a Custom Config File

```ini
[Service]
ExecStart=/usr/local/bin/fmpp --config /etc/fmpp/production.conf monitor
```

### Run as Current User

For per-user monitoring, use a template unit:

```ini
[Unit]
Description=FMPP file monitor for %i

[Service]
Type=simple
User=%i
ExecStart=/home/%i/.local/bin/fmpp monitor

[Install]
WantedBy=multi-user.target
```

Save as `/usr/lib/systemd/system/fmpp@.service`, then:

```bash
systemctl enable --now fmpp@yourusername
```

After any service file changes, reload systemd:

```bash
sudo systemctl daemon-reload
sudo systemctl restart fmpp.service
```

---

## Managing the Service

| Action | Command |
|--------|---------|
| Start | `sudo systemctl start fmpp.service` |
| Stop | `sudo systemctl stop fmpp.service` |
| Restart | `sudo systemctl restart fmpp.service` |
| Enable at boot | `sudo systemctl enable fmpp.service` |
| Disable at boot | `sudo systemctl disable fmpp.service` |
| Check status | `sudo systemctl status fmpp.service` |
| Check if active | `sudo systemctl is-active fmpp.service` |
| Check if enabled | `sudo systemctl is-enabled fmpp.service` |

---

## Viewing Logs

FMPP logs to the journal. Use `journalctl` to inspect output:

```bash
# Follow logs in real time
journalctl -u fmpp.service -f

# Last 100 lines
journalctl -u fmpp.service -n 100

# Logs since today
journalctl -u fmpp.service --since today

# Error-level messages only
journalctl -u fmpp.service -p err

# Specific time range
journalctl -u fmpp.service --since "2026-01-01" --until "2026-01-02"
```

---

## Removing the Service

```bash
sudo systemctl stop fmpp.service
sudo systemctl disable fmpp.service
sudo rm /usr/lib/systemd/system/fmpp.service
sudo systemctl daemon-reload
sudo systemctl reset-failed
```
