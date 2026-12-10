#!/bin/bash
# Refresh MD5SUMS + SHA256SUMS for release artifacts in dist/.
set -euo pipefail
OUT=${1:?dist dir}
cd "$OUT"
shopt -s nullglob
files=(
  thinos-*-amd64.squashfs
  thinos-*-arm64.squashfs
  thinos-*-amd64-install.iso
  thinos-*-arm64-install.iso
  thinos-*-amd64-usb.img
  thinos-*-arm64-usb.img
  thinos-*-raspi5.img
  thinos-ui.tar
)
[[ ${#files[@]} -gt 0 ]] || { echo "no artifacts in $OUT"; exit 1; }
md5sum "${files[@]}" > MD5SUMS
sha256sum "${files[@]}" > SHA256SUMS
echo "Wrote $OUT/MD5SUMS and $OUT/SHA256SUMS"
cat MD5SUMS
