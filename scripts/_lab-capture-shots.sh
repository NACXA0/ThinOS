#!/bin/bash
set -euo pipefail
REPO=/home/vdi-lab/thinos-git
OUT_WALK=$REPO/out/walk-states
OUT_DOC=$REPO/out/product-shots
cd "$REPO"

python3 - <<'PY'
from pathlib import Path
for f in ["ui/gui/main.c", "tests/walk-states.sh"]:
  p = Path(f)
  p.write_bytes(p.read_bytes().replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
  print("fixed", f)
PY

echo "=== rebuild gui ==="
sudo bash build/scripts/build-gui.sh "$REPO" "$REPO/dist" trixie http://mirrors.ustc.edu.cn/debian amd64
sudo chmod a+rx "$REPO/dist/thinos-gui"
ls -lah "$REPO/dist/thinos-gui"

echo "=== walk-states ==="
rm -rf "$OUT_WALK"
mkdir -p "$OUT_WALK"
export THINOS_GUI="$REPO/dist/thinos-gui"
bash tests/walk-states.sh "$OUT_WALK"
ls -lah "$OUT_WALK"

echo "=== map product shots (walk filenames only) ==="
rm -rf "$OUT_DOC"
mkdir -p "$OUT_DOC"
for f in splash login connecting vm_select error lock admin \
  admin-connect admin-network admin-usb admin-bluetooth \
  admin-sound admin-display admin-language admin-power \
  admin-performance admin-about power-menu qs-panel power-popover; do
  [[ -f "$OUT_WALK/$f.png" ]] && cp -f "$OUT_WALK/$f.png" "$OUT_DOC/$f.png"
done

ls -lah "$OUT_DOC"
echo "CAPTURE_OK"
