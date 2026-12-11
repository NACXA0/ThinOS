#!/usr/bin/env bash
# Offline gate: required Penpot baseline PNGs exist under assets/design-baseline/
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BASE="$ROOT/assets/design-baseline"
missing=0

require() {
  local f="$1"
  if [[ ! -f "$BASE/$f" ]]; then
    echo "MISSING $f"
    missing=$((missing + 1))
  elif [[ ! -s "$BASE/$f" ]]; then
    echo "EMPTY $f"
    missing=$((missing + 1))
  else
    echo "OK $f ($(wc -c <"$BASE/$f") bytes)"
  fi
}

echo "== check-baseline-present =="

# Full screens
for f in \
  1080/login.png \
  1080/login-fail.png \
  1080/splash.png \
  1080/error.png \
  1080/lock.png \
  1080/power-menu.png \
  1080/admin.png \
  1080/select-vm.png \
  1080/flow.png
do
  require "$f"
done

# Admin windows
for f in \
  1080/admin-connect.png \
  1080/admin-network.png \
  1080/admin-usb.png \
  1080/admin-bluetooth.png \
  1080/admin-sound.png \
  1080/admin-display.png \
  1080/admin-language.png \
  1080/admin-power.png \
  1080/admin-performance.png \
  1080/admin-about.png
do
  require "$f"
done

# Dialogs
for f in \
  1080/dialog-power-shutdown.png \
  1080/dialog-bt-remove.png \
  1080/dialog-error-log.png \
  1080/dialog-host-shutdown.png \
  1080/dialog-host-reboot.png
do
  require "$f"
done

# QS
for f in \
  qs/quick-settings-on.png \
  qs/quick-settings-off.png
do
  require "$f"
done

if [[ ! -f "$BASE/MANIFEST.md" ]]; then
  echo "MISSING MANIFEST.md"
  missing=$((missing + 1))
fi

if [[ "$missing" -ne 0 ]]; then
  echo "FAIL check-baseline-present ($missing missing/empty)"
  exit 1
fi
echo "OK check-baseline-present"
