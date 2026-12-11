#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
OUT=$REPO/dist
cd "$REPO"
python3 scripts/_lab-fix-crlf.py
chmod +x scripts/run-thinos-kvm.sh build/scripts/build-media.sh build/hooks/run-all.sh \
  rootfs-overlay/usr/share/initramfs-tools/hooks/thinos-live \
  rootfs-overlay/usr/share/initramfs-tools/scripts/local-top/thinos-ram

# ensure rootfs initrd scripts have no CRLF and +x (already rebuilt earlier)
sudo python3 - <<'PY'
from pathlib import Path
for f in [
  "dist/rootfs/usr/share/initramfs-tools/hooks/thinos-live",
  "dist/rootfs/usr/share/initramfs-tools/scripts/local-top/thinos-ram",
]:
  p = Path(f)
  if p.exists():
    p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
    p.chmod(0o755)
    print("rootfs fixed", f)
PY

sudo bash build/scripts/build-media.sh "$REPO" "$OUT" 0.1.0 amd64 generic
sudo chown vdi-lab:vdi-lab "$OUT"/thinos-0.1.0-amd64-install.iso \
  "$OUT"/thinos-0.1.0-amd64-usb.img "$OUT"/MD5SUMS "$OUT"/SHA256SUMS 2>/dev/null || true
ls -lah "$OUT"/thinos-0.1.0-amd64-install.iso

mkdir -p /tmp/thinos-iso
sudo umount /tmp/thinos-iso 2>/dev/null || true
sudo mount -o loop,ro "$OUT"/thinos-0.1.0-amd64-install.iso /tmp/thinos-iso
sudo rm -rf /tmp/iso-initrd
sudo unmkinitramfs /tmp/thinos-iso/thinos/initrd.img /tmp/iso-initrd
echo "=== thinos in ISO initrd ==="
sudo find /tmp/iso-initrd -name 'thinos*'
echo "=== grub ==="
cat /tmp/thinos-iso/thinos/grub.cfg
sudo umount /tmp/thinos-iso

if [[ -x scripts/publish-lab.sh ]]; then
  sudo bash scripts/publish-lab.sh || true
fi
echo "MEDIA_OK"
