#!/usr/bin/env bash
# Run thinos-gui --walk-states under xvfb and collect screenshots.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="${1:-$ROOT/out/walk-states}"
BIN="${THINOS_GUI:-$ROOT/dist/thinos-gui}"

# CSS resolves via cwd-relative ui/gui/data — always run from repo root.
cd "$ROOT"

mkdir -p "$OUT"
if [[ ! -x "$BIN" ]]; then
    echo "MISSING $BIN — run: sudo make gui"
    exit 1
fi

if ! command -v xvfb-run >/dev/null; then
    echo "xvfb-run missing; install xvfb"
    exit 1
fi

rm -f "$OUT"/*.png
echo "== walk-states → $OUT =="
xvfb-run -a -s "-screen 0 1920x1080x24" \
  env GTK_THEME=Adwaita \
  "$BIN" --walk-states --screenshot-dir "$OUT"

missing=0
# Inline list avoids CRLF-tainted bash array elements from Windows uploads.
for n in splash login connecting vm_select error lock admin \
  admin-connect admin-network admin-bluetooth admin-usb \
  admin-sound admin-display admin-language admin-power \
  admin-performance admin-about \
  power-menu qs-panel power-popover; do
  if [[ -s "$OUT/${n}.png" ]]; then
    echo "OK ${n}.png ($(wc -c <"$OUT/${n}.png") bytes)"
  else
    echo "MISSING ${n}.png"
    missing=$((missing + 1))
  fi
done
[[ "$missing" -eq 0 ]] || exit 1
echo "OK walk-states (all required shots present)"
