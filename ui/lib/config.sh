#!/bin/bash
# Config load / merge. Owners: builtin < global URL < MAC override.
# shellcheck shell=bash
# shellcheck source=common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

BUILTIN_CFG="$THINOS_ETC/config.json"
MERGED_CFG="$THINOS_ETC/config.merged.json"
GLOBAL_CACHE="$THINOS_STATE/config.global.json"
MAC_CACHE="$THINOS_STATE/config.mac.json"

cfg_get() {
  local key=$1 default=${2:-}
  jq -r --arg k "$key" --arg d "$default" '.[$k] // $d' "$MERGED_CFG" 2>/dev/null || echo "$default"
}

# Merge JSON objects: later files win on key conflict.
json_merge() {
  local out=$1; shift
  local files=("$@")
  local args=()
  local f
  for f in "${files[@]}"; do
    [[ -f "$f" ]] || continue
    if jq empty "$f" 2>/dev/null; then
      args+=("$f")
    else
      log warning "skip invalid JSON: $f"
    fi
  done
  if ((${#args[@]} == 0)); then
    echo '{}' >"$out"
    return 1
  fi
  jq -s 'reduce .[] as $i ({}; . * $i)' "${args[@]}" >"$out"
}

merge_configs() {
  json_merge "$MERGED_CFG" "$BUILTIN_CFG" "$GLOBAL_CACHE" "$MAC_CACHE" || {
    cp -f "$BUILTIN_CFG" "$MERGED_CFG"
    log warning "config merge failed; using builtin"
  }
  chmod 644 "$MERGED_CFG" 2>/dev/null || true
}
