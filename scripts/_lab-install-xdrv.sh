#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
ROOTFS=$REPO/dist/rootfs
OUT=$REPO/dist
sudo umount "$ROOTFS/dev" 2>/dev/null || true
sudo umount "$ROOTFS/proc" 2>/dev/null || true
sudo umount "$ROOTFS/sys" 2>/dev/null || true
sudo mkdir -p "$ROOTFS/tmp/debs"
sudo rm -f "$ROOTFS/tmp/debs/"*
sudo cp /var/cache/apt/archives/xserver-xorg-video-qxl*.deb "$ROOTFS/tmp/debs/"
sudo cp /var/cache/apt/archives/xserver-xorg-video-fbdev*.deb "$ROOTFS/tmp/debs/"
sudo cp /var/cache/apt/archives/xserver-xorg-video-vesa*.deb "$ROOTFS/tmp/debs/"
python3 - <<'PY'
from pathlib import Path
d = Path("/home/vdi-lab/thinos-git/dist/rootfs/tmp/debs")
for f in list(d.iterdir()):
  if "%3a" in f.name:
    f.rename(d / f.name.replace("%3a", ":"))
print("debs:", list(d.iterdir()))
PY
sudo mount --bind /dev "$ROOTFS/dev"
sudo mount --bind /proc "$ROOTFS/proc"
sudo mount --bind /sys "$ROOTFS/sys"
sudo chroot "$ROOTFS" bash -c 'dpkg -i /tmp/debs/*.deb'
sudo umount "$ROOTFS/dev"
sudo umount "$ROOTFS/proc"
sudo umount "$ROOTFS/sys"
sudo rm -rf "$ROOTFS/tmp/debs"
ls -la "$ROOTFS/usr/lib/xorg/modules/drivers/"
sudo rm -f "$OUT/thinos-0.1.0-amd64.squashfs"
sudo mksquashfs "$ROOTFS" "$OUT/thinos-0.1.0-amd64.squashfs" -comp zstd -Xcompression-level 15 -noappend -e boot
sudo chown vdi-lab:vdi-lab "$OUT/thinos-0.1.0-amd64.squashfs"
sudo bash "$REPO/build/scripts/build-media.sh" "$REPO" "$OUT" 0.1.0 amd64 generic
sudo chown vdi-lab:vdi-lab "$OUT/thinos-0.1.0-amd64-install.iso"
echo DEBS_OK
