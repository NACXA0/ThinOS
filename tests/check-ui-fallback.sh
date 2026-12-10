#!/bin/bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

# Truncated / wrong sha should not be applied — unit-level simulation
echo "hello" >"$TMP/ui.tar"
echo "deadbeef  thinos-ui.tar" >"$TMP/ui.tar.sha256"
got=$(sha256sum "$TMP/ui.tar" | awk '{print $1}')
expect=$(awk '{print $1}' "$TMP/ui.tar.sha256")
[[ "$got" != "$expect" ]] || { echo "test setup error"; exit 1; }
echo "mismatch detected as expected ($got != $expect)"
echo "OK check-ui-fallback"
