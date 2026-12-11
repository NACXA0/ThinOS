#!/usr/bin/env bash
# Offline gate: banned / stale UI copy must not appear in user-visible sources
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
GUI="$ROOT/ui/gui"
fail=0

echo "== check-ui-copy =="

scan() {
  local pattern="$1"
  local desc="$2"
  local hits
  hits=$(grep -rnE --include='*.c' --include='*.h' --include='*.ui' --include='*.css' \
    "$pattern" "$GUI" 2>/dev/null || true)
  if [[ -n "$hits" ]]; then
    echo "FAIL $desc"
    echo "$hits"
    fail=$((fail + 1))
  else
    echo "OK no match: $desc"
  fi
}

# Management nav must not include 安全 (as a dedicated settings group label)
scan 'gtk_label_new\("安全"\)|label"\s*>安全<' 'nav/label 安全'

# User-visible copy referring to the removed session overlay bar
scan '会话底栏' 'user-visible 会话底栏 copy'

# English leftovers in .ui string tables (identifiers in .c are OK until Build)
scan 'translatable="yes">[^<]*(Shutdown|Cancel)[^<]*<' 'English Shutdown/Cancel in strings.ui'

if [[ "$fail" -ne 0 ]]; then
  echo "FAIL check-ui-copy ($fail)"
  exit 1
fi
echo "OK check-ui-copy"
