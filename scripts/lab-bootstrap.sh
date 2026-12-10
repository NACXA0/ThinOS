#!/bin/bash
# Run on the lab VM as root. Idempotent lab stack installer.
# Credentials come from environment or scripts/lab.env (never hardcode secrets).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$ROOT/scripts/lab.env" ]]; then
  set -a
  # shellcheck source=/dev/null
  source "$ROOT/scripts/lab.env"
  set +a
fi

export DEBIAN_FRONTEND=noninteractive
LAB_USER="${LAB_USER:-labuser}"
LAB_HOME="${LAB_HOME:-/home/${LAB_USER}}"
THINOS_WWW=/var/www/thinos
UPSTREAM_SRC="${UPSTREAM_SRC:-${IMAGES_SRC:-${LAB_HOME}/upstream}}"
RAVADA_DEB="${RAVADA_DEB:-${UPSTREAM_SRC}/ravada_2.4.6_debian-13_all.deb}"
QCOW="${QCOW:-${UPSTREAM_SRC}/debian-13-nocloud-amd64.qcow2}"
REPO="${REPO:-${LAB_HOME}/thinos}"

if [[ -z "${RAVADA_DB_PASS:-}" ]]; then
  echo "FATAL: set RAVADA_DB_PASS (e.g. in scripts/lab.env)" >&2
  exit 1
fi
if [[ -z "${RAVADA_PASS:-}" ]]; then
  echo "FATAL: set RAVADA_PASS for the Ravada admin account" >&2
  exit 1
fi
RAVADA_USER="${RAVADA_USER:-admin}"
DBPASS="$RAVADA_DB_PASS"

echo "==> kvm check"
[[ -e /dev/kvm ]] || { echo "FATAL: /dev/kvm missing"; exit 1; }

echo "==> apt update"
apt-get update

echo "==> packages (this takes a while)"
# Note: do NOT install standalone dnsmasq — conflicts with libvirt's dnsmasq on :53
apt-get install -y \
  qemu-kvm libvirt-daemon-system libvirt-clients virtinst bridge-utils \
  nginx mariadb-server \
  mmdebstrap squashfs-tools xorriso shellcheck git jq curl ca-certificates \
  rsync python3 ovmf \
  libvirt-daemon-config-network libvirt-daemon-config-nwfilter \
  genisoimage cloud-image-utils

if id "$LAB_USER" >/dev/null 2>&1; then
  usermod -aG kvm,libvirt "$LAB_USER" 2>/dev/null || true
fi

echo "==> directories"
mkdir -p "$THINOS_WWW/tftp" /var/lib/libvirt/images "$REPO"
if id "$LAB_USER" >/dev/null 2>&1; then
  chown -R "${LAB_USER}:${LAB_USER}" "$REPO" 2>/dev/null || true
fi
chown -R www-data:www-data "$THINOS_WWW" || true

if [[ -f "$REPO/netboot/nginx-thinos.conf" ]]; then
  cp "$REPO/netboot/nginx-thinos.conf" /etc/nginx/sites-available/thinos
  ln -sfn /etc/nginx/sites-available/thinos /etc/nginx/sites-enabled/thinos
  rm -f /etc/nginx/sites-enabled/default
fi
cat >/etc/nginx/sites-available/thinos <<'EOF'
server {
    listen 80 default_server;
    server_name _;
    root /var/www/thinos;
    autoindex on;
    access_log /var/log/nginx/thinos-access.log;
    location / {
        try_files $uri $uri/ =404;
    }
}
EOF
ln -sfn /etc/nginx/sites-available/thinos /etc/nginx/sites-enabled/thinos
rm -f /etc/nginx/sites-enabled/default
systemctl enable --now nginx
systemctl reload nginx || systemctl restart nginx

echo "==> libvirt + mariadb"
systemctl enable --now libvirtd
systemctl enable --now mariadb
virsh net-start default 2>/dev/null || true
virsh net-autostart default 2>/dev/null || true

echo "==> Ravada"
if [[ -f "$RAVADA_DEB" ]]; then
  dpkg -i "$RAVADA_DEB" || apt-get install -y -f
  ln -sf /usr/bin/kvm /usr/bin/kvm-spice || true
fi

mysql <<SQL || true
CREATE DATABASE IF NOT EXISTS ravada;
CREATE USER IF NOT EXISTS 'rvd_user'@'localhost' IDENTIFIED BY '${DBPASS}';
GRANT ALL ON ravada.* TO 'rvd_user'@'localhost';
FLUSH PRIVILEGES;
SQL

cat >/etc/ravada.conf <<EOF
db:
  user: rvd_user
  password: ${DBPASS}
EOF
chmod 600 /etc/ravada.conf

systemctl enable --now rvd_back 2>/dev/null || true
systemctl enable --now rvd_front 2>/dev/null || true

if [[ -x /usr/sbin/rvd_back ]]; then
  if command -v expect >/dev/null; then
    expect <<EOF
set timeout 30
spawn /usr/sbin/rvd_back --add-user ${RAVADA_USER}
expect {
  -re (?i)password { send "${RAVADA_PASS}\r"; exp_continue }
  -re (?i)admin { send "y\r"; exp_continue }
  eof
}
EOF
  else
    echo "NOTE: install expect, or create admin manually: sudo rvd_back --add-user ${RAVADA_USER}"
  fi
fi

echo "==> import desktop qcow2"
DESKTOP_PASS="${DESKTOP_VM_PASS:-debian}"
if [[ -f "$QCOW" ]] && ! virsh dominfo thinos-desktop >/dev/null 2>&1; then
  install -o libvirt-qemu -g kvm -m 644 "$QCOW" /var/lib/libvirt/images/thinos-desktop.qcow2
  qemu-img resize /var/lib/libvirt/images/thinos-desktop.qcow2 20G || true
  SEED_DIR=/var/lib/libvirt/images/thinos-seed
  rm -rf "$SEED_DIR"
  mkdir -p "$SEED_DIR"
  cat >"$SEED_DIR/user-data" <<UDEF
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
UDEF
  cat >"$SEED_DIR/meta-data" <<'MDEF'
instance-id: thinos-desktop-1
local-hostname: thinos-desktop
MDEF
  if command -v cloud-localds >/dev/null; then
    cloud-localds /var/lib/libvirt/images/thinos-seed.iso "$SEED_DIR/user-data" "$SEED_DIR/meta-data"
    SEED_DISK=",--disk path=/var/lib/libvirt/images/thinos-seed.iso,device=cdrom"
  else
    SEED_DISK=""
  fi
  # shellcheck disable=SC2086
  virt-install --name thinos-desktop \
    --memory 2048 --vcpus 2 \
    --disk path=/var/lib/libvirt/images/thinos-desktop.qcow2,format=qcow2 \
    ${SEED_DISK} \
    --import --osinfo detect=on,require=off \
    --network network=default \
    --graphics spice,listen=0.0.0.0 \
    --channel spicevmc \
    --video qxl \
    --noautoconsole || true
fi

echo "==> iPXE binaries"
mkdir -p "$THINOS_WWW/tftp"
cd /tmp
curl -fsSL -o undionly.kpxe https://boot.ipxe.org/undionly.kpxe || true
curl -fsSL -o ipxe.efi https://boot.ipxe.org/x86_64-efi/ipxe.efi || true
curl -fsSL -o ipxe.iso https://boot.ipxe.org/ipxe.iso || true
cp -f undionly.kpxe ipxe.efi "$THINOS_WWW/tftp/" 2>/dev/null || true
cp -f ipxe.iso "$THINOS_WWW/" 2>/dev/null || true
cp -f "$REPO/netboot/thinos.ipxe" "$THINOS_WWW/" 2>/dev/null || true
cp -f "$REPO/netboot/config.json.example" "$THINOS_WWW/config.json" 2>/dev/null || true
chown -R www-data:www-data "$THINOS_WWW"

echo "==> status"
virsh list --all || true
systemctl is-active nginx libvirtd mariadb || true
dpkg -l ravada 2>/dev/null | tail -1 || true
command -v mmdebstrap
command -v mksquashfs
echo "BOOTSTRAP_DONE"
