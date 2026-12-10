#!/bin/bash
# Ensure DB config and services, then add Ravada admin user.
# Requires RAVADA_DB_PASS and RAVADA_PASS (from env or scripts/lab.env).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$ROOT/scripts/lab.env" ]]; then
  set -a
  # shellcheck source=/dev/null
  source "$ROOT/scripts/lab.env"
  set +a
fi

: "${RAVADA_DB_PASS:?set RAVADA_DB_PASS}"
: "${RAVADA_PASS:?set RAVADA_PASS}"
RAVADA_USER="${RAVADA_USER:-admin}"
DBPASS="$RAVADA_DB_PASS"

cat >/etc/ravada.conf <<EOF
db:
  user: rvd_user
  password: ${DBPASS}
EOF
chmod 600 /etc/ravada.conf

mysql <<SQL || true
CREATE DATABASE IF NOT EXISTS ravada;
CREATE USER IF NOT EXISTS 'rvd_user'@'localhost' IDENTIFIED BY '${DBPASS}';
GRANT ALL ON ravada.* TO 'rvd_user'@'localhost';
FLUSH PRIVILEGES;
SQL

ln -sf /usr/bin/kvm /usr/bin/kvm-spice || true

systemctl enable --now rvd_back 2>/dev/null || true
systemctl enable --now rvd_front 2>/dev/null || true
systemctl restart rvd_back 2>/dev/null || true
systemctl restart rvd_front 2>/dev/null || true
sleep 2
systemctl --no-pager --full status rvd_back rvd_front 2>/dev/null | head -40 || true

if command -v expect >/dev/null; then
  expect <<EOF
spawn /usr/sbin/rvd_back --add-user ${RAVADA_USER}
expect "password"
send "${RAVADA_PASS}\r"
expect "password"
send "${RAVADA_PASS}\r"
expect "admin"
send "y\r"
expect eof
EOF
else
  echo "MANUAL: sudo rvd_back --add-user ${RAVADA_USER}  (set password interactively, admin=yes)"
fi

ss -lntp | grep -E ':80|:3000|:8080|:8081' || true
curl -kI https://127.0.0.1/ 2>/dev/null | head -5 || curl -I http://127.0.0.1/ 2>/dev/null | head -5 || true
echo RAVADA_SETUP_DONE
