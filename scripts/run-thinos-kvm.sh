#!/bin/bash
# Boot ThinOS in nested KVM (direct kernel + ISO as data CD) and capture serial.
set -euo pipefail
export LIBVIRT_DEFAULT_URI=qemu:///system

REPO=${REPO:-/home/vdi-lab/thinos-git}
ISO=${ISO:-$REPO/dist/thinos-0.1.0-amd64-install.iso}
LIBIMG=/var/lib/libvirt/images
DISK=$LIBIMG/thinos-test.qcow2
NAME=thinos-test
LOG=${LOG:-/home/vdi-lab/thinos-kvm.log}
SERIAL_LOG=$LIBIMG/thinos-serial.log
MEM_MB=${MEM_MB:-4096}
VCPUS=${VCPUS:-2}
OVMF_CODE=${OVMF_CODE:-/usr/share/OVMF/OVMF_CODE_4M.fd}
OVMF_VARS=${OVMF_VARS:-/usr/share/OVMF/OVMF_VARS_4M.fd}

ensure_default_net() {
  if virsh net-info default >/dev/null 2>&1; then
    sudo virsh net-start default 2>/dev/null || true
    sudo virsh net-autostart default 2>/dev/null || true
    return 0
  fi
  cat >/tmp/default-net.xml <<'XML'
<network>
  <name>default</name>
  <forward mode='nat'/>
  <bridge name='virbr0' stp='on' delay='0'/>
  <ip address='192.168.122.1' netmask='255.255.255.0'>
    <dhcp>
      <range start='192.168.122.2' end='192.168.122.254'/>
    </dhcp>
  </ip>
</network>
XML
  sudo virsh net-define /tmp/default-net.xml
  sudo virsh net-start default
  sudo virsh net-autostart default
}

echo "=== ensure network ===" | tee "$LOG"
ensure_default_net

[[ -f "$ISO" ]] || { echo "missing ISO: $ISO" | tee -a "$LOG"; exit 1; }
sudo cp -f "$ISO" "$LIBIMG/$(basename "$ISO")"
ISO="$LIBIMG/$(basename "$ISO")"
sudo chmod a+r "$ISO"

sudo virsh destroy "$NAME" 2>/dev/null || true
sudo virsh undefine "$NAME" --nvram 2>/dev/null || true
sudo virsh undefine "$NAME" 2>/dev/null || true

sudo qemu-img create -f qcow2 "$DISK" 8G
sudo chown libvirt-qemu:kvm "$DISK" 2>/dev/null || true
sudo rm -f "$SERIAL_LOG"
sudo touch "$SERIAL_LOG"
sudo chmod 666 "$SERIAL_LOG"

echo "=== extract kernel/initrd from ISO ===" | tee -a "$LOG"
mnt=/tmp/thinos-iso-kvm
sudo mkdir -p "$mnt"
sudo umount "$mnt" 2>/dev/null || true
sudo mount -o loop,ro "$ISO" "$mnt"
sudo cp -f "$mnt/thinos/vmlinuz" "$LIBIMG/thinos-vmlinuz"
sudo cp -f "$mnt/thinos/initrd.img" "$LIBIMG/thinos-initrd.img"
sudo umount "$mnt"
sudo chmod a+r "$LIBIMG/thinos-vmlinuz" "$LIBIMG/thinos-initrd.img"

KARGS='quiet boot=thinos thinos.local=1 thinos.squashfs=/thinos/thinos.squashfs console=tty0 console=ttyS0,115200n8'

echo "=== direct kernel boot (ISO attached as CD for squashfs) ===" | tee -a "$LOG"
sudo virt-install \
  --connect qemu:///system \
  --name "$NAME" \
  --memory "$MEM_MB" \
  --vcpus "$VCPUS" \
  --cpu host-passthrough \
  --disk "path=$DISK,format=qcow2,bus=virtio,size=8" \
  --disk "path=$ISO,device=cdrom,bus=sata,readonly=on" \
  --os-variant debian13 \
  --network network=default,model=virtio \
  --graphics spice,listen=127.0.0.1 \
  --video virtio \
  --channel spicevmc \
  --serial file,path="$SERIAL_LOG" \
  --console file,path="$SERIAL_LOG" \
  --boot "kernel=$LIBIMG/thinos-vmlinuz,initrd=$LIBIMG/thinos-initrd.img,kernel_args=$KARGS" \
  --noautoconsole \
  --wait 0 \
  2>&1 | tee -a "$LOG"

sleep 3
sudo virsh list --all | tee -a "$LOG"
echo "=== wait for boot (150s) ===" | tee -a "$LOG"
FOUND=0
for i in $(seq 1 30); do
  sleep 5
  echo "--- t=$((i*5))s ---" | tee -a "$LOG"
  # strip ANSI for readability in summary lines
  sudo tail -n 60 "$SERIAL_LOG" 2>/dev/null | sed 's/\x1b\[[0-9;]*[a-zA-Z]//g' | tee -a "$LOG" || true
  if sudo grep -aEq 'ThinOS: RAM root ready|ThinOS: preparing|ThinOS: copying|thinos-gui|login:|Started ThinOS' "$SERIAL_LOG" 2>/dev/null; then
    echo "BOOT_MARKER_FOUND" | tee -a "$LOG"
    FOUND=1
    sleep 20
    sudo tail -n 100 "$SERIAL_LOG" 2>/dev/null | sed 's/\x1b\[[0-9;]*[a-zA-Z]//g' | tee -a "$LOG" || true
    break
  fi
  if sudo grep -aEq 'Kernel panic|end Kernel panic|ThinOS: squashfs missing|available memory .* stop' "$SERIAL_LOG" 2>/dev/null; then
    echo "BOOT_FATAL" | tee -a "$LOG"
    break
  fi
done

# If direct kernel failed to attach CD / empty serial, try qemu raw
if [[ $FOUND -eq 0 ]] && ! sudo grep -aq 'Linux version\|ThinOS:' "$SERIAL_LOG" 2>/dev/null; then
  echo "=== virt-install produced no kernel output; try qemu-system direct ===" | tee -a "$LOG"
  sudo virsh destroy "$NAME" 2>/dev/null || true
  sudo virsh undefine "$NAME" --nvram 2>/dev/null || true
  sudo rm -f "$SERIAL_LOG"
  sudo touch "$SERIAL_LOG"
  sudo chmod 666 "$SERIAL_LOG"
  sudo qemu-system-x86_64 \
    -enable-kvm \
    -machine q35 \
    -cpu host \
    -m "$MEM_MB" \
    -smp "$VCPUS" \
    -drive "file=$DISK,if=virtio,format=qcow2" \
    -drive "file=$ISO,media=cdrom,readonly=on" \
    -netdev user,id=net0 \
    -device virtio-net-pci,netdev=net0 \
    -kernel "$LIBIMG/thinos-vmlinuz" \
    -initrd "$LIBIMG/thinos-initrd.img" \
    -append "$KARGS" \
    -serial "file:$SERIAL_LOG" \
    -display none \
    -daemonize \
    -pidfile /tmp/thinos-qemu.pid \
    2>&1 | tee -a "$LOG"
  for i in $(seq 1 30); do
    sleep 5
    echo "--- qemu t=$((i*5))s ---" | tee -a "$LOG"
    sudo tail -n 40 "$SERIAL_LOG" 2>/dev/null | sed 's/\x1b\[[0-9;]*[a-zA-Z]//g' | tee -a "$LOG" || true
    if sudo grep -aEq 'ThinOS: RAM root ready|ThinOS: preparing|login:|Kernel panic|squashfs missing' "$SERIAL_LOG" 2>/dev/null; then
      echo "BOOT_MARKER_OR_FATAL" | tee -a "$LOG"
      break
    fi
  done
fi

echo "=== domain / qemu state ===" | tee -a "$LOG"
sudo virsh dominfo "$NAME" 2>&1 | tee -a "$LOG" || true
if [[ -f /tmp/thinos-qemu.pid ]]; then
  echo "qemu pid=$(cat /tmp/thinos-qemu.pid)" | tee -a "$LOG"
fi
echo "Serial log: $SERIAL_LOG" | tee -a "$LOG"
echo "KVM_BOOT_DONE" | tee -a "$LOG"
