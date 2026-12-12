#!/bin/bash
set -euo pipefail

systemctl enable systemd-networkd.service
systemctl enable systemd-resolved.service
systemctl enable systemd-timesyncd.service
systemctl enable bluetooth.service
systemctl enable iwd.service 2>/dev/null || true
systemctl enable thinos-login.service
systemctl enable thinos-hostname.service
systemctl enable thinos-fetch-config.service

# Disable noisy / unsafe defaults (suspend may be unmasked at runtime via power page)
systemctl mask systemd-oomd.service 2>/dev/null || true
systemctl mask hibernate.target hybrid-sleep.target 2>/dev/null || true
systemctl mask sleep.target suspend.target 2>/dev/null || true
systemctl disable getty@tty2.service getty@tty3.service getty@tty4.service getty@tty5.service getty@tty6.service 2>/dev/null || true
systemctl mask getty@tty2.service getty@tty3.service getty@tty4.service getty@tty5.service getty@tty6.service 2>/dev/null || true

# Login on tty1 only via thinos-login
systemctl disable getty@tty1.service 2>/dev/null || true
systemctl mask getty@tty1.service 2>/dev/null || true

# journald memory-only
mkdir -p /etc/systemd/journald.conf.d
cat >/etc/systemd/journald.conf.d/thinos.conf <<'EOF'
[Journal]
Storage=volatile
RuntimeMaxUse=32M
RuntimeMaxFileSize=8M
Compress=yes
EOF

# SysRq off
mkdir -p /etc/sysctl.d
cat >/etc/sysctl.d/99-thinos.conf <<'EOF'
kernel.sysrq = 0
kernel.printk = 3 4 1 3
vm.swappiness = 10
EOF

# Xorg: no Ctrl+Alt+Backspace; auto-pick driver (modesetting/qxl/virtio).
# Do not hard-code modesetting — QEMU QXL without DRM then fails to start.
mkdir -p /etc/X11/xorg.conf.d
cat >/etc/X11/xorg.conf.d/10-thinos.conf <<'EOF'
Section "ServerFlags"
    Option "DontVTSwitch" "true"
    Option "DontZap" "true"
EndSection

Section "Device"
    Identifier "Card0"
    Option "TearFree" "true"
EndSection
EOF

# Networkd: DHCP on all ethernet + USB rndis/cdc
mkdir -p /etc/systemd/network
cat >/etc/systemd/network/20-wired.network <<'EOF'
[Match]
Name=en* eth* usb* enx*

[Network]
DHCP=yes
IPv6AcceptRA=yes

[DHCP]
UseNTP=yes
UseHostname=no
UseDomains=yes
EOF

# timesyncd defaults; config.json may override NTP
mkdir -p /etc/systemd/timesyncd.conf.d
cat >/etc/systemd/timesyncd.conf.d/thinos.conf <<'EOF'
[Time]
NTP=ntp.aliyun.com pool.ntp.org
FallbackNTP=time.cloudflare.com
EOF

# Bluetooth: auto-enable, no input agent issues
mkdir -p /etc/bluetooth
cat >/etc/bluetooth/main.conf <<'EOF'
[General]
AutoEnable=true
Class = 0x000540
FastConnectable = true

[Policy]
AutoEnable=true
EOF

echo "30-services done"
