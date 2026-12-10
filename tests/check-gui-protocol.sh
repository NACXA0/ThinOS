#!/bin/bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
FAKE=$ROOT/tests/fake-connect.sh
chmod +x "$FAKE" "$ROOT/ui/bin/ravada-connect" 2>/dev/null || true

# Protocol lines on fd 3
out=$(mktemp)
proto=$(mktemp)
pass=$(mktemp)
echo secret >"$pass"

# Simulate: open fd 3 as file, run fake with pass-fd
(
  exec 3>"$proto"
  FAKE_SCRIPT=ok bash "$FAKE" --user u --pass-fd 0 <"$pass" >"$out"
) || true

grep -q 'PHASE 1 auth' "$proto"
grep -q 'RESULT 1 OK' "$proto"
grep -q 'OK' "$out"

(
  exec 3>"$proto"
  : >"$proto"
  FAKE_SCRIPT=auth_fail bash "$FAKE" --user u --pass-fd 0 <"$pass" >"$out" || true
)
grep -q 'RESULT 1 AUTH_FAIL' "$proto"

rm -f "$out" "$proto" "$pass"
echo "OK check-gui-protocol"
