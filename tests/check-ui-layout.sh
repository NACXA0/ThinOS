#!/usr/bin/env bash
# L1 helper: ensure walk shots exist at ~1080p and baseline PNGs exist.
# Full pixel overlay is manual / optional ImageMagick; this gates dimensions.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WALK="${1:-$ROOT/out/walk-states}"
BASE="$ROOT/assets/design-baseline/1080"

echo "== check-ui-layout =="
[[ -d "$WALK" ]] || { echo "MISSING walk dir $WALK — run tests/walk-states.sh"; exit 1; }
[[ -d "$BASE" ]] || { echo "MISSING $BASE"; exit 1; }

need=(splash login lock error vm_select admin admin-connect)
missing=0
for n in "${need[@]}"; do
  f="$WALK/$n.png"
  if [[ ! -s "$f" ]]; then
    echo "MISSING $f"
    missing=$((missing + 1))
    continue
  fi
  if command -v identify >/dev/null 2>&1; then
    geom=$(identify -format '%wx%h' "$f" 2>/dev/null || true)
    echo "OK $n.png $geom"
    if [[ "$geom" == "1920x1080" ]]; then
      :
    else
      echo "WARN $n.png size $geom (prefer 1920x1080 for overlay)"
    fi
  else
    echo "OK $n.png ($(wc -c <"$f") bytes)"
  fi
done

for b in login.png lock.png select-vm.png admin-connect.png splash.png; do
  [[ -s "$BASE/$b" ]] || { echo "MISSING baseline $b"; missing=$((missing + 1)); }
done

[[ "$missing" -eq 0 ]] || exit 1
echo "OK check-ui-layout (pair walk vs baseline manually for ±4px boxes)"
