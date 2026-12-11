#!/bin/bash
# Invoked inside chroot after overlay/ui/hooks are staged under /tmp.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
export THINOS_VERSION="${THINOS_VERSION:-0.1.0}"

if [[ -d /tmp/overlay ]]; then
  cp -a /tmp/overlay/. /
fi
if [[ -d /tmp/thinos-ui-src ]]; then
  :
fi
# firmware list already at /tmp/firmware.bluetooth if copied as file

# initramfs hooks/scripts must be executable (git on Windows may drop +x)
chmod +x /usr/share/initramfs-tools/hooks/thinos-live \
  /usr/share/initramfs-tools/scripts/init-premount/thinos-ram \
  /usr/share/initramfs-tools/scripts/thinos 2>/dev/null || true

bash /tmp/thinos-hooks/00-base.sh
bash /tmp/thinos-hooks/10-firmware.sh
bash /tmp/thinos-hooks/20-locale.sh
bash /tmp/thinos-hooks/30-services.sh
bash /tmp/thinos-hooks/40-ui-builtin.sh

# Rebuild initrd after overlay so thinos-ram + thinos-live are included.
# Kernel package install happens before customize hooks, so this step is required.
if command -v update-initramfs >/dev/null; then
  update-initramfs -u -k all
else
  echo "WARN: update-initramfs missing" >&2
fi

bash /tmp/thinos-hooks/90-cleanup.sh
echo "run-all done"
