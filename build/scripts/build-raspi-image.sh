#!/bin/bash
# Build a Raspberry Pi bootable SD/USB image from ThinOS dist/ rootfs + squashfs.
# Layout: GPT · FAT32 "bootfs" (firmware + kernel + initrd + squashfs + cmdline).
set -euo pipefail

REPO=${1:?repo}
OUT=${2:?out}
VERSION=${3:-0.1.0}
ARCH=${4:-arm64}

SQUASH="$OUT/thinos-${VERSION}-${ARCH}.squashfs"
ROOTFS="$OUT/rootfs"
IMG_NAME="thinos-${VERSION}-raspi5.img"
IMG="$OUT/$IMG_NAME"
STAGE="$OUT/raspi-staging"

die() { echo "FATAL: $*" >&2; exit 1; }

[[ "$ARCH" == "arm64" ]] || die "raspi5 image requires ARCH=arm64 (got $ARCH)"
[[ -f "$SQUASH" ]] || die "missing $SQUASH — run make image PLATFORM=raspi5 first"
[[ -d "$ROOTFS" ]] || die "missing $ROOTFS"

command -v parted >/dev/null || die "install parted"
command -v mkfs.vfat >/dev/null || die "install dosfstools"

rm -rf "$STAGE"
mkdir -p "$STAGE/thinos"

# --- Collect firmware ---
FW=""
for d in "$ROOTFS/usr/lib/raspi-firmware" "$ROOTFS/boot/firmware" "$ROOTFS/boot"; do
  if [[ -d "$d" ]] && compgen -G "$d/*.dat" >/dev/null 2>&1; then
    FW=$d
    break
  fi
done
[[ -n "$FW" ]] || die "raspi firmware not found in rootfs (install raspi-firmware)"

cp -a "$FW"/. "$STAGE/" 2>/dev/null || true
# Prefer known boot files if present
for f in bootcode.bin start*.elf fixup*.dat *.dtb overlays; do
  if [[ -e "$FW/$f" ]] || compgen -G "$FW/$f" >/dev/null 2>&1; then
    cp -a "$FW"/$f "$STAGE/" 2>/dev/null || true
  fi
done

# --- Kernel / initrd ---
# Pi 5: kernel_2712.img / initramfs_2712; also accept Debian vmlinuz naming.
KSRC=""
ISRC=""
for cand in \
  "$ROOTFS/boot/firmware/kernel_2712.img" \
  "$ROOTFS/boot/vmlinuz-"*rpi-2712* \
  "$ROOTFS/boot/vmlinuz-"*rpi* \
  "$ROOTFS/boot/vmlinuz-"*
do
  [[ -f "$cand" ]] || continue
  KSRC=$cand
  break
done
[[ -n "$KSRC" ]] || die "no kernel image under rootfs/boot"

for cand in \
  "$ROOTFS/boot/firmware/initramfs_2712" \
  "$ROOTFS/boot/initrd.img-$(basename "$KSRC" | sed 's/^vmlinuz-//')" \
  "$ROOTFS/boot/initrd.img-"*
do
  [[ -f "$cand" ]] || continue
  ISRC=$cand
  break
done
[[ -n "$ISRC" ]] || die "no initrd under rootfs/boot"

cp -f "$KSRC" "$STAGE/kernel8.img"
# Pi 5 looks for kernel_2712.img when present
cp -f "$KSRC" "$STAGE/kernel_2712.img"
cp -f "$ISRC" "$STAGE/initramfs8"
cp -f "$ISRC" "$STAGE/initramfs_2712"

cp -f "$SQUASH" "$STAGE/thinos/thinos.squashfs"
if [[ -f "$REPO/netboot/config.json.example" ]]; then
  cp -f "$REPO/netboot/config.json.example" "$STAGE/thinos/config.json"
fi
if [[ -f "$OUT/thinos-ui.tar" ]]; then
  cp -f "$OUT/thinos-ui.tar" "$STAGE/thinos/"
  [[ -f "$OUT/thinos-ui.tar.sha256" ]] && cp -f "$OUT/thinos-ui.tar.sha256" "$STAGE/thinos/"
fi

# Device trees
if [[ -d "$ROOTFS/usr/lib/linux-image-"* ]] || [[ -d "$ROOTFS/boot/dtbs" ]]; then
  find "$ROOTFS/usr/lib/linux-image-"* "$ROOTFS/boot/dtbs" "$ROOTFS/boot/firmware" \
    -name 'bcm2712*.dtb' -o -name 'bcm2711*.dtb' 2>/dev/null \
    | while read -r dtb; do cp -f "$dtb" "$STAGE/" 2>/dev/null || true; done
fi
[[ -d "$ROOTFS/boot/firmware/overlays" ]] && cp -a "$ROOTFS/boot/firmware/overlays" "$STAGE/" || true
[[ -d "$ROOTFS/usr/lib/raspi-firmware/overlays" ]] && cp -a "$ROOTFS/usr/lib/raspi-firmware/overlays" "$STAGE/" || true

cat >"$STAGE/config.txt" <<'EOF'
# ThinOS Raspberry Pi 5
arm_64bit=1
kernel=kernel_2712.img
initramfs initramfs_2712 followkernel
dtparam=audio=on
dtoverlay=vc4-kms-v3d
max_framebuffers=2
disable_overscan=1
EOF

cat >"$STAGE/cmdline.txt" <<'EOF'
console=serial0,115200 console=tty1 thinos.local=1 thinos.squashfs=/thinos/thinos.squashfs quiet
EOF

# --- Disk image ---
SQ_MB=$(( ($(stat -c%s "$SQUASH") + 1048575) / 1048576 ))
IMG_MB=$(( SQ_MB + 384 ))
(( IMG_MB < 2048 )) && IMG_MB=2048
rm -f "$IMG"
truncate -s "${IMG_MB}M" "$IMG"

LOOP=$(losetup --find --show --partscan "$IMG")
cleanup_loop() { losetup -d "$LOOP" 2>/dev/null || true; }
trap cleanup_loop EXIT

# Pi bootloaders prefer MBR; hybrid MBR+FAT is widely compatible for SD cards.
parted -s "$LOOP" mklabel msdos
parted -s "$LOOP" mkpart primary fat32 1MiB 100%
parted -s "$LOOP" set 1 boot on
sleep 1
PART="${LOOP}p1"
[[ -b "$PART" ]] || PART="${LOOP}1"
mkfs.vfat -F32 -n THINOSBOOT "$PART"
MNT="$OUT/raspi-mnt"
rm -rf "$MNT"
mkdir -p "$MNT"
mount "$PART" "$MNT"
cp -a "$STAGE"/. "$MNT/"
sync
umount "$MNT"
cleanup_loop
trap - EXIT

(
  cd "$OUT"
  md5sum "$IMG_NAME" "$(basename "$SQUASH")" "thinos-ui.tar" > MD5SUMS.raspi5 2>/dev/null || \
    md5sum "$IMG_NAME" "$(basename "$SQUASH")" > MD5SUMS.raspi5
  sha256sum "$IMG_NAME" "$(basename "$SQUASH")" "thinos-ui.tar" > SHA256SUMS.raspi5 2>/dev/null || \
    sha256sum "$IMG_NAME" "$(basename "$SQUASH")" > SHA256SUMS.raspi5
  # Merge into main checksum files when present
  if [[ -f MD5SUMS ]]; then
    grep -v "raspi5.img\|${IMG_NAME}" MD5SUMS > MD5SUMS.tmp || true
    cat MD5SUMS.raspi5 >> MD5SUMS.tmp
    mv MD5SUMS.tmp MD5SUMS
  else
    cp MD5SUMS.raspi5 MD5SUMS
  fi
  if [[ -f SHA256SUMS ]]; then
    grep -v "raspi5.img\|${IMG_NAME}" SHA256SUMS > SHA256SUMS.tmp || true
    cat SHA256SUMS.raspi5 >> SHA256SUMS.tmp
    mv SHA256SUMS.tmp SHA256SUMS
  else
    cp SHA256SUMS.raspi5 SHA256SUMS
  fi
)

echo "RASPI_IMG: $IMG ($(du -h "$IMG" | awk '{print $1}'))"
echo "Write with: sudo dd if=$IMG of=/dev/sdX bs=4M status=progress oflag=sync"
echo "RASPI_MEDIA_OK"
