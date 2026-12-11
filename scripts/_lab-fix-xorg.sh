#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
ROOTFS=$REPO/dist/rootfs
cd "$REPO"

python3 - <<'PY'
from pathlib import Path
for f in [
  "build/hooks/30-services.sh",
  "ui/bin/thinos-login",
  "scripts/run-thinos-kvm.sh",
  "build/packages.amd64",
]:
  p = Path(f)
  p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
  print("fixed", f)
PY

# Update Xorg config in existing rootfs
sudo tee "$ROOTFS/etc/X11/xorg.conf.d/10-thinos.conf" >/dev/null <<'EOF'
Section "ServerFlags"
    Option "DontVTSwitch" "true"
    Option "DontZap" "true"
EndSection

Section "Device"
    Identifier "Card0"
    Option "TearFree" "true"
EndSection
EOF

# Update thinos-login in rootfs (builtin UI path)
if [[ -f "$ROOTFS/usr/local/thinos/bin/thinos-login" ]]; then
  sudo cp -f ui/bin/thinos-login "$ROOTFS/usr/local/thinos/bin/thinos-login"
  sudo chmod 755 "$ROOTFS/usr/local/thinos/bin/thinos-login"
fi

# Install video drivers into rootfs
sudo mount --bind /dev "$ROOTFS/dev"
sudo mount --bind /proc "$ROOTFS/proc"
sudo mount --bind /sys "$ROOTFS/sys"
sudo mount --bind /dev/pts "$ROOTFS/dev/pts"
cleanup() {
  sudo umount "$ROOTFS/dev/pts" 2>/dev/null || true
  sudo umount "$ROOTFS/dev" 2>/dev/null || true
  sudo umount "$ROOTFS/proc" 2>/dev/null || true
  sudo umount "$ROOTFS/sys" 2>/dev/null || true
}
trap cleanup EXIT

sudo cp /etc/resolv.conf "$ROOTFS/etc/resolv.conf" 2>/dev/null || true
sudo chroot "$ROOTFS" bash -c 'export DEBIAN_FRONTEND=noninteractive; apt-get update -qq; apt-get install -y --no-install-recommends xserver-xorg-video-qxl xserver-xorg-video-fbdev xserver-xorg-video-vesa; apt-get clean; rm -rf /var/lib/apt/lists/*'
cleanup
trap - EXIT

ls -la "$ROOTFS/usr/lib/xorg/modules/drivers/"

# Remake squashfs + ISO (initrd unchanged)
OUT=$REPO/dist
SQ=$OUT/thinos-0.1.0-amd64.squashfs
sudo rm -f "$SQ"
sudo mksquashfs "$ROOTFS" "$SQ" -comp zstd -Xcompression-level 15 -noappend -e boot
sudo chown vdi-lab:vdi-lab "$SQ"
sudo bash build/scripts/build-media.sh "$REPO" "$OUT" 0.1.0 amd64 generic
sudo chown vdi-lab:vdi-lab "$OUT"/thinos-0.1.0-amd64-install.iso \
  "$OUT"/thinos-0.1.0-amd64-usb.img "$OUT"/MD5SUMS "$OUT"/SHA256SUMS 2>/dev/null || true
echo "XORG_FIX_OK"
