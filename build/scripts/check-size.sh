#!/bin/bash
set -euo pipefail
REPORT=${1:?}
MAX_SQUASH=${2:-550}
MAX_FW=${3:-20}

# shellcheck disable=SC1090
source <(grep -E '^[a-z_]+=[0-9]+' "$REPORT" || true)

squashfs_mb=${squashfs_mb:-0}
firmware_mb=${firmware_mb:-0}

fail=0
if (( squashfs_mb > MAX_SQUASH )); then
  echo "FAIL: squashfs ${squashfs_mb}MB > ${MAX_SQUASH}MB"
  fail=1
fi
if (( firmware_mb > MAX_FW )); then
  echo "FAIL: firmware ${firmware_mb}MB > ${MAX_FW}MB"
  fail=1
fi
if (( fail )); then
  echo "To raise limits, attach before/after size-report.txt in the same change."
  exit 1
fi
echo "OK: squashfs=${squashfs_mb}MB firmware=${firmware_mb}MB"
