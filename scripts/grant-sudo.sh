#!/bin/bash
# Run as root on the lab VM console (once).
# Usage: LAB_USER=myuser bash scripts/grant-sudo.sh
set -euo pipefail

LAB_USER="${LAB_USER:-labuser}"
if ! id "$LAB_USER" >/dev/null 2>&1; then
  echo "FATAL: user '$LAB_USER' does not exist" >&2
  exit 1
fi

usermod -aG sudo,kvm,libvirt "$LAB_USER" 2>/dev/null || usermod -aG sudo "$LAB_USER"
echo "${LAB_USER} ALL=(ALL) NOPASSWD:ALL" >"/etc/sudoers.d/${LAB_USER}"
chmod 440 "/etc/sudoers.d/${LAB_USER}"
visudo -cf "/etc/sudoers.d/${LAB_USER}"
echo "OK: ${LAB_USER} now has passwordless sudo."
echo "Next: bash ~/thinos/scripts/lab-bootstrap.sh"
