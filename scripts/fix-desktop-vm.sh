#!/bin/bash
# Recreate the lab desktop VM used for SPICE testing.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$ROOT/scripts/lab.env" ]]; then
  set -a
  # shellcheck source=/dev/null
  source "$ROOT/scripts/lab.env"
  set +a
fi

LAB_USER="${LAB_USER:-labuser}"
LAB_HOME="${LAB_HOME:-/home/${LAB_USER}}"
QCOW="${QCOW:-/var/lib/libvirt/images/thinos-desktop.qcow2}"
SRC="${SRC:-${LAB_HOME}/upstream/debian-13-nocloud-amd64.qcow2}"
SEED="${SEED:-/var/lib/libvirt/images/thinos-seed.iso}"
SEED_DIR=/tmp/thinos-seed
DESKTOP_PASS="${DESKTOP_VM_PASS:-debian}"

virsh destroy thinos-desktop 2>/dev/null || true
virsh undefine thinos-desktop 2>/dev/null || true

if [[ ! -f "$QCOW" ]]; then
  install -o libvirt-qemu -g kvm -m 644 "$SRC" "$QCOW"
  qemu-img resize "$QCOW" 20G || true
fi

rm -rf "$SEED_DIR"
mkdir -p "$SEED_DIR"
cat >"$SEED_DIR/user-data" <<EOF
#cloud-config
users:
  - name: debian
    sudo: ALL=(ALL) NOPASSWD:ALL
    shell: /bin/bash
    lock_passwd: false
    plain_text_passwd: ${DESKTOP_PASS}
ssh_pwauth: true
chpasswd:
  list: |
    root:${DESKTOP_PASS}
    debian:${DESKTOP_PASS}
  expire: false
package_update: true
packages:
  - xfce4
  - xfce4-terminal
  - spice-vdagent
  - mpv
  - lightdm
runcmd:
  - systemctl enable --now spice-vdagentd || true
  - systemctl set-default graphical.target || true
EOF
printf 'instance-id: thinos-desktop-1\nlocal-hostname: thinos-desktop\n' >"$SEED_DIR/meta-data"
cloud-localds "$SEED" "$SEED_DIR/user-data" "$SEED_DIR/meta-data"

virt-install --name thinos-desktop \
  --memory 2048 --vcpus 2 \
  --disk path="$QCOW",format=qcow2 \
  --disk path="$SEED",device=cdrom \
  --import --osinfo detect=on,require=off \
  --network network=default \
  --graphics spice,listen=0.0.0.0 \
  --channel spicevmc \
  --video qxl \
  --noautoconsole

virsh list --all
virsh domdisplay thinos-desktop || true
echo VM_OK
