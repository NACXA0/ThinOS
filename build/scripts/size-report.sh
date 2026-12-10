#!/bin/bash
# size-report.sh <rootfs-or-empty> <squashfs> <outfile>
set -euo pipefail
ROOTFS=${1:-}
SQUASH=${2:-}
OUT=${3:-out/size-report.txt}

mkdir -p "$(dirname "$OUT")"

squash_mb=0
if [[ -f "$SQUASH" ]]; then
  squash_mb=$(du -m "$SQUASH" | awk '{print $1}')
fi

kernel_mb=0
spice_mb=0
fw_mb=0
rest_mb=0

if [[ -n "$ROOTFS" && -d "$ROOTFS" ]]; then
  kernel_mb=$(du -sm "$ROOTFS"/lib/modules 2>/dev/null | awk '{print $1}' || echo 0)
  kernel_mb=$((kernel_mb + $(du -sm "$ROOTFS"/boot 2>/dev/null | awk '{print $1}' || echo 0)))
  spice_mb=$(du -sm \
    "$ROOTFS"/usr/lib/*/libspice* \
    "$ROOTFS"/usr/lib/*/libgtk* \
    "$ROOTFS"/usr/lib/*/gstreamer* \
    "$ROOTFS"/usr/lib/*/libgst* \
    "$ROOTFS"/usr/bin/remote-viewer \
    "$ROOTFS"/usr/bin/virt-viewer \
    2>/dev/null | awk '{s+=$1} END{print s+0}')
  fw_mb=$(du -sm "$ROOTFS"/lib/firmware "$ROOTFS"/usr/lib/firmware 2>/dev/null | awk '{s+=$1} END{print s+0}')
  total_root=$(du -sm "$ROOTFS" | awk '{print $1}')
  rest_mb=$((total_root - kernel_mb - spice_mb - fw_mb))
  if (( rest_mb < 0 )); then rest_mb=0; fi
fi

{
  echo "squashfs_mb=$squash_mb"
  echo "kernel_mb=$kernel_mb"
  echo "spice_mb=$spice_mb"
  echo "firmware_mb=$fw_mb"
  echo "rest_mb=$rest_mb"
  echo "generated_at=$(date -u +%Y-%m-%dT%H:%M:%SZ)"
} >"$OUT"

echo "=== ThinOS size report ==="
cat "$OUT"
