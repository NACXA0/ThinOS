#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
ROOTFS=$REPO/dist/rootfs
OUT=$REPO/dist
cd "$REPO"
python3 - <<'PY'
from pathlib import Path
for f in ["ui/bin/thinos-login", "rootfs-overlay/etc/systemd/system/thinos-login.service"]:
  p = Path(f)
  p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
  print("fixed", f)
PY
sudo cp -f ui/bin/thinos-login "$ROOTFS/usr/local/thinos/bin/thinos-login"
sudo chmod 755 "$ROOTFS/usr/local/thinos/bin/thinos-login"
sudo cp -f rootfs-overlay/etc/systemd/system/thinos-login.service \
  "$ROOTFS/etc/systemd/system/thinos-login.service"
sudo umount "$ROOTFS/dev" 2>/dev/null || true
sudo umount "$ROOTFS/proc" 2>/dev/null || true
sudo umount "$ROOTFS/sys" 2>/dev/null || true
sudo mkdir -p "$ROOTFS/dev" "$ROOTFS/proc" "$ROOTFS/sys" "$ROOTFS/run" "$ROOTFS/tmp" "$ROOTFS/var/log"
sudo rm -f "$OUT/thinos-0.1.0-amd64.squashfs"
sudo mksquashfs "$ROOTFS" "$OUT/thinos-0.1.0-amd64.squashfs" -comp zstd -Xcompression-level 15 -noappend -e boot
sudo chown vdi-lab:vdi-lab "$OUT/thinos-0.1.0-amd64.squashfs"
sudo bash build/scripts/build-media.sh "$REPO" "$OUT" 0.1.0 amd64 generic
sudo chown vdi-lab:vdi-lab "$OUT/thinos-0.1.0-amd64-install.iso"
bash scripts/run-thinos-kvm.sh
# Wait for GUI settle
sleep 20
sudo virsh screenshot thinos-test /tmp/thinos-gui4.png
ls -lah /tmp/thinos-gui4.png
sudo strings /var/lib/libvirt/images/thinos-serial.log | tail -40
echo PATCH_LOGIN_OK
