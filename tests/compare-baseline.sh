#!/usr/bin/env bash
# Structural compare: walk-states shots exist and baseline PNGs exist.
# Pixel-perfect GTK≠Penpot is not required; flag empty/tiny shots as P0.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WALK="${1:-$ROOT/out/walk-states}"
BASE="$ROOT/assets/design-baseline"
fail=0

echo "== compare-baseline =="

bash "$ROOT/tests/check-baseline-present.sh"

if [[ ! -d "$WALK" ]]; then
  echo "WARN no walk dir $WALK — run tests/walk-states.sh first"
  exit 0
fi

min_bytes=8000
for shot in splash login connecting vm_select error lock admin; do
  f="$WALK/$shot.png"
  if [[ ! -f "$f" ]]; then
    echo "P0 MISSING walk shot $shot.png"
    fail=$((fail + 1))
    continue
  fi
  sz=$(wc -c <"$f")
  if [[ "$sz" -lt "$min_bytes" ]]; then
    echo "P0 TINY walk shot $shot.png ($sz bytes)"
    fail=$((fail + 1))
  else
    echo "OK walk $shot.png ($sz bytes)"
  fi
done

# Map critical admin baselines that must exist for IA (already gated)
for f in \
  1080/admin-connect.png \
  1080/admin-usb.png \
  1080/admin-bluetooth.png \
  1080/dialog-power-shutdown.png \
  1080/dialog-error-log.png
do
  [[ -s "$BASE/$f" ]] || { echo "P0 baseline $f"; fail=$((fail + 1)); }
done

if [[ "$fail" -ne 0 ]]; then
  echo "FAIL compare-baseline ($fail)"
  exit 1
fi
echo "OK compare-baseline"
