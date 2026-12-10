#!/bin/bash
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive

# Remove docs/man to save space
rm -rf /usr/share/doc/* /usr/share/man/* /usr/share/info/* /usr/share/lintian/* \
  /usr/share/locale/*/LC_MESSAGES/*.mo 2>/dev/null || true
# Keep zh_CN and C locale messages if present
find /usr/share/locale -mindepth 1 -maxdepth 1 ! -name 'zh_CN*' ! -name 'zh_Hans*' ! -name 'C' -exec rm -rf {} + 2>/dev/null || true

apt-get clean
rm -rf /var/lib/apt/lists/* /var/cache/apt/archives/*.deb /tmp/* /var/tmp/*

# Drop machine-id so first boot regenerates
truncate -s 0 /etc/machine-id || true
rm -f /var/lib/dbus/machine-id

# Remove temp hook copies
rm -rf /tmp/thinos-hooks /tmp/firmware.bluetooth /tmp/fw-keep /tmp/thinos-ui-src

# Ensure no openssh-server / python3 / cups slipped in via recommends
apt-get -y purge openssh-server cups cups-daemon python3 python3-minimal 2>/dev/null || true
apt-get -y autoremove --purge 2>/dev/null || true

echo "90-cleanup done"
