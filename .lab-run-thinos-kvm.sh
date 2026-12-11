#!/bin/bash
set -euo pipefail
ISO=/home/vdi-lab/thinos-git/dist/thinos-0.1.0-amd64-install.iso
DISK=/home/vdi-lab/images/thinos-test.qcow2
NAME=thinos-test
LOG=/home/vdi-lab/thinos-kvm.log

echo "=== packages ==="
dpkg -l | grep -E 'virtinst|ovmf|qemu-system-x86|libvirt-daemon' || true
ls /usr/share/OVMF 2>/dev/null || ls /usr/share/qemu/OVMF* 2>/dev/null || echo NO_OVMF

echo "=== net ==="
virsh net-list --all || true
if ! virsh net-info default >/dev/null 2>&1; then
  echo "default network missing"
else
  virsh net-start default 2>/dev/null || true
fi

echo "=== iso ==="
ls -lah "$ISO"
file "$ISO"
xorriso -indev "$ISO" -ls / 2>&1 | head -50 || true

# Destroy old domain if any
virsh destroy "$NAME" 2>/dev/null || true
virsh undefine "$NAME" --nvram 2>/dev/null || true
virsh undefine "$NAME" 2>/dev/null || true

mkdir -p /home/vdi-lab/images
rm -f "$DISK"
qemu-img create -f qcow2 "$DISK" 8G

OVMF_CODE=""
OVMF_VARS=""
for c in /usr/share/OVMF/OVMF_CODE_4M.fd /usr/share/OVMF/OVMF_CODE.fd /usr/share/qemu/OVMF_CODE.fd; do
  [[ -f "$c" ]] && OVMF_CODE=$c && break
done
for v in /usr/share/OVMF/OVMF_VARS_4M.fd /usr/share/OVMF/OVMF_VARS.fd /usr/share/qemu/OVMF_VARS.fd; do
  [[ -f "$v" ]] && OVMF_VARS=$v && break
done

echo "OVMF_CODE=$OVMF_CODE"
echo "OVMF_VARS=$OVMF_VARS"

EXTRA=()
if [[ -n "$OVMF_CODE" ]]; then
  EXTRA+=(--boot "uefi,loader=$OVMF_CODE")
  # virt-install prefers --boot uefi when ovmf package present
fi

# Prefer serial console for headless capture
rm -f "$LOG"
: >"$LOG"

virt-install \
  --name "$NAME" \
  --memory 2048 \
  --vcpus 2 \
  --cpu host-passthrough \
  --disk "path=$DISK,format=qcow2,bus=virtio" \
  --cdrom "$ISO" \
  --os-variant debian13 \
  --network network=default,model=virtio \
  --graphics none \
  --console pty,target_type=serial \
  --serial pty \
  --boot uefi \
  --noautoconsole \
  --wait 0 \
  2>&1 | tee -a "$LOG" || true

sleep 2
virsh list --all | tee -a "$LOG"
echo "=== console dump (first boot) ==="
# Give GRUB/kernel time
sleep 8
timeout 25 virsh console "$NAME" --force 2>&1 | tee -a "$LOG" || true
echo "=== qemu log ==="
virsh dumpxml "$NAME" 2>/dev/null | head -40 || true
ls -la /var/log/libvirt/qemu/"$NAME".log 2>/dev/null && tail -80 /var/log/libvirt/qemu/"$NAME".log || true
