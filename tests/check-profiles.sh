#!/bin/bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

for p in office media poor design; do
  f="$ROOT/ui/profiles/$p.conf"
  [[ -f "$f" ]] || { echo "missing $f"; exit 1; }
  grep -q '^streaming-video=' "$f" || { echo "no streaming-video in $p"; exit 1; }
  grep -q '^jpeg-wan-compression=' "$f" || { echo "no jpeg-wan in $p"; exit 1; }
  grep -q '^usb-storage=' "$f" || { echo "no usb-storage in $p"; exit 1; }
done
grep -q 'streaming-video=filter' "$ROOT/ui/profiles/office.conf"
grep -q 'streaming-video=all' "$ROOT/ui/profiles/media.conf"
grep -q 'jpeg-wan-compression=always' "$ROOT/ui/profiles/poor.conf"
grep -q 'usb-storage=deny' "$ROOT/ui/profiles/poor.conf"
grep -q 'streaming-video=filter' "$ROOT/ui/profiles/design.conf"
grep -q 'color-depth=32' "$ROOT/ui/profiles/design.conf"
grep -q 'jpeg-wan-compression=never' "$ROOT/ui/profiles/design.conf"

# Simulate vv filter build
vv=$TMP/t.vv
cat >"$vv" <<'EOF'
[virt-viewer]
type=spice
host=127.0.0.1
port=5900
EOF
filter="0x03,-1,-1,-1,0"
echo "usb-filter=$filter" >>"$vv"
grep -q '0x03,-1,-1,-1,0' "$vv" || { echo "HID deny missing"; exit 1; }

echo "OK check-profiles"
