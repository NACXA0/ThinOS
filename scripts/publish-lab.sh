#!/bin/bash
# Publish built artifacts to the lab nginx root.
# Optional: source scripts/lab.env for LAB_HTTP / RAVADA_URL / SUPPORT_CONTACT.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$ROOT/scripts/lab.env" ]]; then
  # shellcheck disable=SC1091
  set -a
  # shellcheck source=/dev/null
  source "$ROOT/scripts/lab.env"
  set +a
fi

OUT="${OUT:-$ROOT/dist}"
WWW="${WWW:-/var/www/thinos}"
LAB_HTTP="${LAB_HTTP:-http://127.0.0.1}"
RAVADA_URL="${RAVADA_URL:-http://127.0.0.1:8081}"
SUPPORT_CONTACT="${SUPPORT_CONTACT:-lab helpdesk}"

mkdir -p "$WWW"
# Prefer host-arch squashfs if several exist
if compgen -G "$OUT"/thinos-*-amd64.squashfs >/dev/null; then
  cp -f "$OUT"/thinos-*-amd64.squashfs "$WWW/thinos.squashfs"
elif compgen -G "$OUT"/thinos-*-arm64.squashfs >/dev/null; then
  cp -f "$OUT"/thinos-*-arm64.squashfs "$WWW/thinos.squashfs"
else
  cp -f "$OUT"/thinos-*.squashfs "$WWW/thinos.squashfs"
fi
cp -f "$OUT"/thinos-ui.tar "$OUT"/thinos-ui.tar.sha256 "$OUT"/size-report.txt "$WWW/" 2>/dev/null || true
cp -f "$OUT"/rootfs/boot/vmlinuz-* "$WWW/vmlinuz" 2>/dev/null || true
cp -f "$OUT"/rootfs/boot/initrd.img-* "$WWW/initrd.img" 2>/dev/null || true

cat >"$WWW/config.json" <<EOF
{
  "ravada_url": "${RAVADA_URL}",
  "default_profile": "office",
  "ui_url": "${LAB_HTTP}/thinos-ui.tar",
  "ui_sha256_url": "${LAB_HTTP}/thinos-ui.tar.sha256",
  "config_url": "${LAB_HTTP}/config.json",
  "support_contact": "${SUPPORT_CONTACT}",
  "ntp": ["ntp.aliyun.com", "pool.ntp.org"],
  "timezone": "Asia/Shanghai",
  "idle_minutes": 15,
  "reconnect_tries": 3,
  "reconnect_delay_sec": 2,
  "usb_allow": [],
  "admin_user": "admin",
  "admin_password_hash": "${ADMIN_PASSWORD_HASH:-}"
}
EOF

chown -R www-data:www-data "$WWW" 2>/dev/null || true
ls -lh "$WWW"
virsh list --all 2>/dev/null || true
echo PUBLISH_OK
