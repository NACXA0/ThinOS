#!/bin/bash
# Build install media from dist/.
#   ARCH=amd64  → hybrid ISO + USB img (GRUB x86_64-efi)
#   ARCH=arm64 PLATFORM=generic → UEFI ISO (grub aarch64-efi) when modules exist
#   PLATFORM=raspi5 → delegates to build-raspi-image.sh
set -euo pipefail

REPO=${1:?repo root}
OUT=${2:?out dir}
VERSION=${3:-0.1.0}
ARCH=${4:-amd64}
PLATFORM=${5:-generic}

if [[ "$PLATFORM" == "raspi5" ]]; then
  exec bash "$REPO/build/scripts/build-raspi-image.sh" "$REPO" "$OUT" "$VERSION" arm64
fi

SQUASH="$OUT/thinos-${VERSION}-${ARCH}.squashfs"
ROOTFS="$OUT/rootfs"
ISO_NAME="thinos-${VERSION}-${ARCH}-install.iso"
IMG_NAME="thinos-${VERSION}-${ARCH}-usb.img"
ISO="$OUT/$ISO_NAME"
IMG="$OUT/$IMG_NAME"
STAGE="$OUT/iso-staging"
EFI_IMG="$OUT/efi-boot.img"

die() { echo "FATAL: $*" >&2; exit 1; }

[[ -f "$SQUASH" ]] || die "missing $SQUASH — run make image first"
[[ -d "$ROOTFS/boot" ]] || die "missing $ROOTFS/boot — keep rootfs from last image build"
command -v xorriso >/dev/null || die "install xorriso"

case "$ARCH" in
  amd64)
    GRUB_EFI_DIR="$ROOTFS/usr/lib/grub/x86_64-efi"
    GRUB_FORMAT=x86_64-efi
    EFI_BOOT_NAME=BOOTX64.EFI
    ;;
  arm64)
    GRUB_EFI_DIR="$ROOTFS/usr/lib/grub/arm64-efi"
    GRUB_FORMAT=arm64-efi
    EFI_BOOT_NAME=BOOTAA64.EFI
    ;;
  *)
    die "unsupported ARCH for GRUB media: $ARCH (use PLATFORM=raspi5 for Pi images)"
    ;;
esac

[[ -d "$GRUB_EFI_DIR" ]] || die "rootfs missing grub modules at $GRUB_EFI_DIR"
[[ -x "$ROOTFS/usr/bin/grub-mkstandalone" ]] || die "rootfs missing grub-mkstandalone"

VMLINUZ=$(ls -1 "$ROOTFS"/boot/vmlinuz-* 2>/dev/null | head -1) || true
INITRD=$(ls -1 "$ROOTFS"/boot/initrd.img-* 2>/dev/null | head -1) || true
[[ -n "$VMLINUZ" && -f "$VMLINUZ" ]] || die "no vmlinuz in rootfs/boot"
[[ -n "$INITRD" && -f "$INITRD" ]] || die "no initrd in rootfs/boot"

rm -rf "$STAGE"
mkdir -p "$STAGE/thinos" "$STAGE/boot/grub" "$STAGE/EFI/BOOT"

cp -f "$SQUASH" "$STAGE/thinos/thinos.squashfs"
cp -f "$VMLINUZ" "$STAGE/thinos/vmlinuz"
cp -f "$INITRD" "$STAGE/thinos/initrd.img"
if [[ -f "$REPO/netboot/config.json.example" ]]; then
  cp -f "$REPO/netboot/config.json.example" "$STAGE/thinos/config.json"
fi
if [[ -f "$OUT/thinos-ui.tar" ]]; then
  cp -f "$OUT/thinos-ui.tar" "$STAGE/thinos/thinos-ui.tar"
  [[ -f "$OUT/thinos-ui.tar.sha256" ]] && cp -f "$OUT/thinos-ui.tar.sha256" "$STAGE/thinos/"
fi

cat >"$STAGE/boot/grub/grub.cfg" <<'EOF'
set default=0
set timeout=5
set gfxpayload=keep

menuentry "ThinOS 安装 / 体验 (全内存)" {
  insmod part_gpt
  insmod fat
  insmod iso9660
  search --no-floppy --set=root --file /thinos/thinos.squashfs
  linux /thinos/vmlinuz quiet boot=thinos thinos.local=1 thinos.squashfs=/thinos/thinos.squashfs console=tty0 console=ttyS0,115200n8
  initrd /thinos/initrd.img
}

menuentry "ThinOS (串口调试)" {
  search --no-floppy --set=root --file /thinos/thinos.squashfs
  linux /thinos/vmlinuz quiet boot=thinos thinos.local=1 thinos.squashfs=/thinos/thinos.squashfs console=tty0 console=ttyS0,115200n8
  initrd /thinos/initrd.img
}
EOF
cp -f "$STAGE/boot/grub/grub.cfg" "$STAGE/thinos/grub.cfg"

mkdir -p "$ROOTFS/tmp/thinos-grub"
cp -f "$STAGE/boot/grub/grub.cfg" "$ROOTFS/tmp/thinos-grub/grub.cfg"
chroot "$ROOTFS" /usr/bin/grub-mkstandalone \
  -O "$GRUB_FORMAT" \
  -o /tmp/thinos-grub/"$EFI_BOOT_NAME" \
  "boot/grub/grub.cfg=/tmp/thinos-grub/grub.cfg"
cp -f "$ROOTFS/tmp/thinos-grub/$EFI_BOOT_NAME" "$STAGE/EFI/BOOT/$EFI_BOOT_NAME"
# Removable media often looks for BOOTX64.EFI even on some arm boards; keep primary name.
rm -rf "$ROOTFS/tmp/thinos-grub"

rm -f "$EFI_IMG"
truncate -s 8M "$EFI_IMG"
EFI_MNT="$OUT/efi-mnt"
rm -rf "$EFI_MNT"
mkdir -p "$EFI_MNT"
EFI_LOOP=$(losetup --find --show "$EFI_IMG")
mkfs.vfat -n ESP "$EFI_LOOP" >/dev/null
mount "$EFI_LOOP" "$EFI_MNT"
mkdir -p "$EFI_MNT/EFI/BOOT"
cp -f "$STAGE/EFI/BOOT/$EFI_BOOT_NAME" "$EFI_MNT/EFI/BOOT/$EFI_BOOT_NAME"
sync
umount "$EFI_MNT"
losetup -d "$EFI_LOOP"
rmdir "$EFI_MNT" 2>/dev/null || true

rm -f "$ISO"
xorriso -as mkisofs \
  -R -J -joliet-long \
  -V "THINOSISO" \
  -o "$ISO" \
  -eltorito-alt-boot \
  -e efi-boot.img \
  -no-emul-boot \
  -isohybrid-gpt-basdat \
  -append_partition 2 0xef "$EFI_IMG" \
  -graft-points \
  "thinos=$STAGE/thinos" \
  "boot=$STAGE/boot" \
  "EFI=$STAGE/EFI" \
  "efi-boot.img=$EFI_IMG"

SQ_MB=$(( ($(stat -c%s "$SQUASH") + 1048575) / 1048576 ))
IMG_MB=$(( SQ_MB + 256 ))
(( IMG_MB < 1536 )) && IMG_MB=1536
rm -f "$IMG"
truncate -s "${IMG_MB}M" "$IMG"

LOOP=$(losetup --find --show --partscan "$IMG")
cleanup_loop() { losetup -d "$LOOP" 2>/dev/null || true; }
trap cleanup_loop EXIT

parted -s "$LOOP" mklabel gpt
parted -s "$LOOP" mkpart ESP fat32 1MiB 100%
parted -s "$LOOP" set 1 esp on
parted -s "$LOOP" set 1 boot on
sleep 1
PART="${LOOP}p1"
[[ -b "$PART" ]] || PART="${LOOP}1"
mkfs.vfat -F32 -n THINOSSYS "$PART"
MNT="$OUT/usb-mnt"
rm -rf "$MNT"
mkdir -p "$MNT"
mount "$PART" "$MNT"
mkdir -p "$MNT"/{EFI/BOOT,thinos,boot/grub}
cp -a "$STAGE/thinos/." "$MNT/thinos/"
cp -f "$STAGE/boot/grub/grub.cfg" "$MNT/boot/grub/grub.cfg"
cp -f "$STAGE/EFI/BOOT/$EFI_BOOT_NAME" "$MNT/EFI/BOOT/$EFI_BOOT_NAME"
if [[ "$ARCH" == "amd64" ]]; then
  if [[ -x "$ROOTFS/usr/sbin/grub-install" ]]; then
    "$ROOTFS/usr/sbin/grub-install" --target=i386-pc \
      --boot-directory="$MNT/boot" --recheck "$LOOP" 2>/dev/null || true
  elif command -v grub-install >/dev/null; then
    grub-install --target=i386-pc --boot-directory="$MNT/boot" --recheck "$LOOP" 2>/dev/null || true
  fi
fi
sync
umount "$MNT"
cleanup_loop
trap - EXIT

(
  cd "$OUT"
  md5sum "$ISO_NAME" "$IMG_NAME" "$(basename "$SQUASH")" "thinos-ui.tar" > MD5SUMS
  sha256sum "$ISO_NAME" "$IMG_NAME" "$(basename "$SQUASH")" "thinos-ui.tar" > SHA256SUMS
)

echo "ISO: $ISO ($(du -h "$ISO" | awk '{print $1}'))"
echo "USB: $IMG ($(du -h "$IMG" | awk '{print $1}'))"
echo "Checksums: $OUT/MD5SUMS  $OUT/SHA256SUMS"
echo "MEDIA_OK"
