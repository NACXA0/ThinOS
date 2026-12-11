#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
ROOTFS=$REPO/dist/rootfs
OUT=$REPO/dist
sudo umount "$ROOTFS/dev" 2>/dev/null || true
sudo umount "$ROOTFS/proc" 2>/dev/null || true
sudo umount "$ROOTFS/sys" 2>/dev/null || true
sudo mkdir -p "$ROOTFS/dev" "$ROOTFS/proc" "$ROOTFS/sys" "$ROOTFS/run" "$ROOTFS/tmp" "$ROOTFS/mnt" "$ROOTFS/media"
sudo chmod 1777 "$ROOTFS/tmp"
sudo rm -f "$OUT/thinos-0.1.0-amd64.squashfs"
sudo mksquashfs "$ROOTFS" "$OUT/thinos-0.1.0-amd64.squashfs" -comp zstd -Xcompression-level 15 -noappend -e boot
sudo chown vdi-lab:vdi-lab "$OUT/thinos-0.1.0-amd64.squashfs"
unsquashfs -l "$OUT/thinos-0.1.0-amd64.squashfs" | grep -E 'squashfs-root/(dev|proc|sys|run|tmp)$' || true
ls -lah "$OUT/thinos-0.1.0-amd64.squashfs"
sudo bash "$REPO/build/scripts/build-media.sh" "$REPO" "$OUT" 0.1.0 amd64 generic
sudo chown vdi-lab:vdi-lab "$OUT/thinos-0.1.0-amd64-install.iso"
bash "$REPO/scripts/run-thinos-kvm.sh"
