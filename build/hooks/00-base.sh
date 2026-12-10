#!/bin/bash
# mmdebstrap customize hook: base ThinOS users, dirs, version.
set -euo pipefail

export DEBIAN_FRONTEND=noninteractive

mkdir -p /etc/thinos /usr/local/thinos /var/lib/thinos /var/cache/thinos
mkdir -p /usr/local/thinos/{bin,lib,profiles,builtin}
mkdir -p /etc/thinos/{credentials,override}

cat >/etc/thinos/version <<EOF
VERSION=${THINOS_VERSION:-0.1.0}
BUILD_DATE=$(date -u +%Y-%m-%dT%H:%M:%SZ)
EOF

# kiosk user runs GUI + remote-viewer (not root)
if ! id -u thinos >/dev/null 2>&1; then
  useradd -m -s /usr/sbin/nologin -G audio,video,input,render,bluetooth thinos || true
fi
usermod -aG audio,video,input,render,bluetooth thinos 2>/dev/null || true
mkdir -p /var/lib/thinos
chown thinos:thinos /var/lib/thinos /run/thinos 2>/dev/null || true

# Drop any default getty clutter we will replace
systemctl enable thinos-login.service 2>/dev/null || true
systemctl set-default multi-user.target

# Hostname placeholder; runtime sets thin-<mac>
echo "thinos" >/etc/hostname

cat >/etc/hosts <<'EOF'
127.0.0.1 localhost
10.20.0.5 thinos
::1 localhost ip6-localhost ip6-loopback
EOF

# Local admin account (console recovery). Override at install / first boot.
# Production: set a strong password or lock the account; do not ship lab defaults.
if ! getent passwd admin >/dev/null; then
  useradd -m -s /bin/bash -G sudo admin || true
  if [[ -n "${THINOS_ADMIN_PASS:-}" ]]; then
    echo "admin:${THINOS_ADMIN_PASS}" | chpasswd || true
  else
    passwd -l admin 2>/dev/null || true
  fi
fi

chmod 755 /usr/local/thinos /usr/local/thinos/bin
echo "00-base done"
