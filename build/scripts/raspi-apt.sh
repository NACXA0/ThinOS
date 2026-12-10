#!/bin/bash
# Optional: add Raspberry Pi OS archive inside a rootfs and install Pi 5 kernel.
# Usage (as root, after mmdebstrap): bash raspi-apt.sh /path/to/rootfs
# Env: RPI_MIRROR (default https://archive.raspberrypi.com/debian/)
#      RPI_SUITE  (default bookworm — adjust when trixie raspi archive is preferred)
set -euo pipefail

ROOT=${1:?rootfs}
RPI_MIRROR=${RPI_MIRROR:-https://archive.raspberrypi.com/debian/}
RPI_SUITE=${RPI_SUITE:-bookworm}
KEYRING_URL=${RPI_KEYRING_URL:-https://archive.raspberrypi.com/debian/raspberrypi.gpg.key}

mkdir -p "$ROOT/etc/apt/keyrings" "$ROOT/etc/apt/sources.list.d"
if [[ ! -f "$ROOT/etc/apt/keyrings/raspberrypi.gpg" ]]; then
  curl -fsSL "$KEYRING_URL" | gpg --dearmor >"$ROOT/etc/apt/keyrings/raspberrypi.gpg" \
    || curl -fsSL "$KEYRING_URL" >"$ROOT/tmp/raspberrypi.gpg.key"
  if [[ -f "$ROOT/tmp/raspberrypi.gpg.key" ]]; then
    chroot "$ROOT" bash -lc 'apt-get update && apt-get install -y gnupg && gpg --dearmor </tmp/raspberrypi.gpg.key >/etc/apt/keyrings/raspberrypi.gpg' || true
  fi
fi

cat >"$ROOT/etc/apt/sources.list.d/raspberrypi.list" <<EOF
deb [signed-by=/etc/apt/keyrings/raspberrypi.gpg] ${RPI_MIRROR} ${RPI_SUITE} main
EOF

chroot "$ROOT" apt-get update
# Pi 5 preferred kernel; fall back to v8 metapackage if 2712 missing.
if chroot "$ROOT" apt-cache show linux-image-rpi-2712 >/dev/null 2>&1; then
  chroot "$ROOT" apt-get install -y linux-image-rpi-2712
else
  chroot "$ROOT" apt-get install -y linux-image-rpi-v8 || true
fi
echo "raspi-apt: kernel packages installed (best-effort)"
