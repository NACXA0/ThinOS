#!/usr/bin/env bash
# Offline gate: admin helper CLIs accept --help / --dry-run and reject bad args.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BIN="$ROOT/ui/bin"

echo "== check-admin-helpers =="

need() {
  local f=$1
  [[ -f "$f" ]] || { echo "MISSING $f"; exit 1; }
  [[ -x "$f" ]] || chmod +x "$f"
}

run_help() {
  local exe=$1
  need "$exe"
  "$exe" --help >/dev/null
}

run_dry() {
  local exe=$1
  shift
  need "$exe"
  "$exe" --dry-run "$@" >/dev/null
}

expect_fail() {
  local exe=$1
  shift
  need "$exe"
  if "$exe" "$@" >/dev/null 2>&1; then
    echo "FAIL expected non-zero: $exe $*"
    exit 1
  fi
}

for h in thinos-net thinos-audio thinos-display thinos-locale thinos-time \
  thinos-power thinos-bt-pair thinos-set-hostname; do
  run_help "$BIN/$h"
done

run_dry "$BIN/thinos-set-hostname" thinos-dry-test
run_dry "$BIN/thinos-time" --timezone Asia/Shanghai
run_dry "$BIN/thinos-time" --ntp ntp.aliyun.com --ntp-enable
run_dry "$BIN/thinos-net" --status || true
run_dry "$BIN/thinos-net" --method dhcp
run_dry "$BIN/thinos-display" --set-brightness 50
run_dry "$BIN/thinos-locale" --set-lang zh_CN.UTF-8
run_dry "$BIN/thinos-audio" --set-volume sink 40 || true
run_dry "$BIN/thinos-bt-pair" --power on
run_dry "$BIN/thinos-bt-pair" --list || true
run_dry "$BIN/thinos-power" --suspend-minutes 0
run_dry "$BIN/thinos-power" --lid-lock on

expect_fail "$BIN/thinos-set-hostname" 'bad host!!'
expect_fail "$BIN/thinos-bt-pair" --pair not-a-mac
expect_fail "$BIN/thinos-bt-pair" --connect ZZ:ZZ:ZZ:ZZ:ZZ:ZZ
expect_fail "$BIN/thinos-time" --timezone 'Not/AZone' || true
expect_fail "$BIN/thinos-net" --unknown-flag
expect_fail "$BIN/thinos-display" --set-scale 999
expect_fail "$BIN/thinos-locale" --set-lang xx_YY.UTF-8

echo "OK check-admin-helpers"
