#!/bin/bash
# Shared helpers for ThinOS UI. Source only; do not execute.
# shellcheck shell=bash

THINOS_ROOT=${THINOS_ROOT:-/usr/local/thinos}
THINOS_ETC=${THINOS_ETC:-/etc/thinos}
THINOS_RUN=${THINOS_RUN:-/run/thinos}
THINOS_STATE=${THINOS_STATE:-/var/lib/thinos}

mkdir -p "$THINOS_RUN" "$THINOS_STATE" 2>/dev/null || true
# Ignore EACCES when sourced as non-root during unit tests.

log() {
  local level=$1; shift
  logger -t thinos -p "user.$level" -- "$*" 2>/dev/null || printf '%s %s\n' "$level" "$*" >&2
}

die() {
  log err "$*"
  return 1
}

support_contact() {
  jq -r '.support_contact // "请联系管理员"' "$THINOS_ETC/config.merged.json" 2>/dev/null \
    || echo "请联系管理员"
}

ui_source() {
  if [[ -f "$THINOS_ETC/ui-source" ]]; then
    cat "$THINOS_ETC/ui-source"
  else
    echo "builtin"
  fi
}

# Text-only helpers (no whiptail). Messages go to stderr for operators / tty fallback.
msg_box() {
  local title=$1 text=$2
  printf '[%s]\n%s\n%s\n' "$title" "$text" "$(support_contact)" >&2
}

yes_no() {
  local title=$1 text=$2
  printf '[%s] %s [y/N]: ' "$title" "$text" >&2
  local a
  read -r a || return 1
  [[ "$a" == "y" || "$a" == "Y" || "$a" == "yes" ]]
}

input_box() {
  local title=$1 text=$2 default=${3:-}
  printf '[%s] %s' "$title" "$text" >&2
  [[ -n "$default" ]] && printf ' [%s]' "$default" >&2
  printf ': ' >&2
  local a
  read -r a || return 1
  echo "${a:-$default}"
}

password_box() {
  local title=$1 text=$2
  printf '[%s] %s: ' "$title" "$text" >&2
  local a
  read -rs a || return 1
  printf '\n' >&2
  echo "$a"
}

default_route_mac() {
  local iface mac
  iface=$(ip -4 route show default 2>/dev/null | awk '{for(i=1;i<=NF;i++) if($i=="dev"){print $(i+1); exit}}')
  if [[ -z "$iface" ]]; then
    iface=$(ip -o link show | awk -F': ' '$2 !~ /lo|docker|virbr|veth/ {print $2; exit}')
  fi
  [[ -n "$iface" ]] || { echo ""; return 1; }
  mac=$(cat "/sys/class/net/$iface/address" 2>/dev/null | tr -d ':' | tr 'A-F' 'a-f')
  if command -v ethtool >/dev/null; then
    local perm
    perm=$(ethtool -P "$iface" 2>/dev/null | awk '{print $NF}' | tr -d ':' | tr 'A-F' 'a-f')
    if [[ -n "$perm" && "$perm" != "000000000000" ]]; then
      mac=$perm
    fi
  fi
  echo "$mac"
}

mem_available_mb() {
  awk '/MemAvailable:/ {printf "%d", $2/1024}' /proc/meminfo
}

# GUI path needs ≥2048MB; text path provisional floor 1024MB (pending RSS measure).
ensure_mem_or_halt() {
  local avail need=${1:-2048}
  avail=$(mem_available_mb)
  if (( avail < need )); then
    printf '可用内存 %sMB，低于 %sMB。系统不会启动图形会话。\n%s\n' \
      "$avail" "$need" "$(support_contact)" >&2
    sleep 3600
    exit 1
  fi
}

cleanup_session() {
  pkill -x remote-viewer 2>/dev/null || true
  pkill -x openbox 2>/dev/null || true
  pkill -f spice-client-glib-usb-acl-helper 2>/dev/null || true
  rm -f "$THINOS_RUN/session.pid" "$THINOS_RUN/vv.path"
}
