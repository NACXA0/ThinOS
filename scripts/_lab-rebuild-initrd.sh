#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
ROOTFS=$REPO/dist/rootfs
OUT=$REPO/dist
cd "$REPO"

python3 - <<'PY'
from pathlib import Path
files = [
  "rootfs-overlay/usr/share/initramfs-tools/hooks/thinos-live",
  "rootfs-overlay/usr/share/initramfs-tools/scripts/init-premount/thinos-ram",
  "rootfs-overlay/usr/share/initramfs-tools/scripts/thinos",
  "scripts/run-thinos-kvm.sh",
  "build/scripts/build-media.sh",
  "build/hooks/run-all.sh",
]
for f in files:
  p = Path(f)
  if not p.exists():
    print("missing", f)
    continue
  p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
  if f.endswith(".sh") or "initramfs-tools" in f:
    p.chmod(0o755)
  print("fixed", f)
PY

# Drop stale local-top copy if present
sudo rm -f "$ROOTFS/usr/share/initramfs-tools/scripts/local-top/thinos-ram"
rm -f rootfs-overlay/usr/share/initramfs-tools/scripts/local-top/thinos-ram

sudo mkdir -p "$ROOTFS/usr/share/initramfs-tools/hooks" \
  "$ROOTFS/usr/share/initramfs-tools/scripts/init-premount" \
  "$ROOTFS/usr/share/initramfs-tools/scripts"
sudo cp -f rootfs-overlay/usr/share/initramfs-tools/hooks/thinos-live \
  "$ROOTFS/usr/share/initramfs-tools/hooks/thinos-live"
sudo cp -f rootfs-overlay/usr/share/initramfs-tools/scripts/init-premount/thinos-ram \
  "$ROOTFS/usr/share/initramfs-tools/scripts/init-premount/thinos-ram"
sudo cp -f rootfs-overlay/usr/share/initramfs-tools/scripts/thinos \
  "$ROOTFS/usr/share/initramfs-tools/scripts/thinos"
sudo chmod 755 "$ROOTFS/usr/share/initramfs-tools/hooks/thinos-live" \
  "$ROOTFS/usr/share/initramfs-tools/scripts/init-premount/thinos-ram" \
  "$ROOTFS/usr/share/initramfs-tools/scripts/thinos"

sudo mount --bind /dev "$ROOTFS/dev"
sudo mount --bind /proc "$ROOTFS/proc"
sudo mount --bind /sys "$ROOTFS/sys"
cleanup() {
  sudo umount "$ROOTFS/dev" 2>/dev/null || true
  sudo umount "$ROOTFS/proc" 2>/dev/null || true
  sudo umount "$ROOTFS/sys" 2>/dev/null || true
}
trap cleanup EXIT
sudo chroot "$ROOTFS" bash -c 'export DEBIAN_FRONTEND=noninteractive; update-initramfs -u -k all'
cleanup
trap - EXIT

INITRD=$(ls -1 "$ROOTFS"/boot/initrd.img-* | head -1)
sudo rm -rf /tmp/initrd-check2
sudo unmkinitramfs "$INITRD" /tmp/initrd-check2
echo "=== verify ==="
sudo find /tmp/initrd-check2 -name thinos-ram -o -path '*/scripts/thinos' | sort

SQ=$OUT/thinos-0.1.0-amd64.squashfs
sudo rm -f "$SQ"
sudo mksquashfs "$ROOTFS" "$SQ" -comp zstd -Xcompression-level 15 -noappend -e boot
sudo chown vdi-lab:vdi-lab "$SQ"

sudo bash build/scripts/build-media.sh "$REPO" "$OUT" 0.1.0 amd64 generic
sudo chown vdi-lab:vdi-lab "$OUT"/thinos-0.1.0-amd64-install.iso \
  "$OUT"/thinos-0.1.0-amd64-usb.img "$OUT"/MD5SUMS "$OUT"/SHA256SUMS 2>/dev/null || true
ls -lah "$OUT"/thinos-0.1.0-amd64-install.iso
echo "REBUILD_INITRD_OK"
