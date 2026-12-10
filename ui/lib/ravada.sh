#!/bin/bash
# Ravada 2.4.6 API client — endpoints verified on lab (M0).
# Exit codes: 0 ok, 10 network, 11 auth, 12 parse, 13 notfound, 14 timeout, 20 other
# shellcheck shell=bash
# shellcheck source=config.sh
source "$(dirname "${BASH_SOURCE[0]}")/config.sh"

RAVADA_COOKIE="$THINOS_RUN/ravada.cookie"
RAVADA_JSON="$THINOS_RUN/ravada.last.json"

_ravada_base() {
  # Default lab front is :8081; config may include port.
  cfg_get ravada_url "http://127.0.0.1:8081"
}

_ravada_curl() {
  local method=$1 url=$2 data=${3:-}
  local tries delay i code
  tries=$(cfg_get reconnect_tries 3)
  delay=$(cfg_get reconnect_delay_sec 2)
  code=000
  for ((i = 1; i <= tries; i++)); do
    if [[ -n "$data" ]]; then
      code=$(curl -sS -o "$RAVADA_JSON" -w '%{http_code}' \
        --connect-timeout 5 --max-time 20 \
        -X "$method" \
        -b "$RAVADA_COOKIE" -c "$RAVADA_COOKIE" \
        -d "$data" "$url" 2>/dev/null || echo 000)
    else
      code=$(curl -sS -o "$RAVADA_JSON" -w '%{http_code}' \
        --connect-timeout 5 --max-time 20 \
        -X "$method" \
        -b "$RAVADA_COOKIE" -c "$RAVADA_COOKIE" \
        "$url" 2>/dev/null || echo 000)
    fi
    RAVADA_HTTP_CODE=$code
    case "$code" in
      2??|302|303) return 0 ;;
      401|403) return 11 ;;
      404) return 13 ;;
      000) sleep "$delay" ;;
      *) sleep "$delay" ;;
    esac
  done
  [[ "$code" == "000" ]] && return 10
  return 20
}

# Form login (verified): POST /login login=USER&password=PASS → 302 + mojolicious cookie
# Body via stdin to curl so password does not appear in process argv.
ravada_login() {
  local user=$1 pass=$2
  local base tries delay i code
  base=$(_ravada_base)
  rm -f "$RAVADA_COOKIE"
  tries=$(cfg_get reconnect_tries 3)
  delay=$(cfg_get reconnect_delay_sec 2)
  code=000
  for ((i = 1; i <= tries; i++)); do
    code=$(printf 'login=%s&password=%s' "$user" "$pass" | curl -sS -o "$RAVADA_JSON" -w '%{http_code}' \
      --connect-timeout 5 --max-time 20 \
      -X POST \
      -b "$RAVADA_COOKIE" -c "$RAVADA_COOKIE" \
      --data-binary @- \
      "${base}/login" 2>/dev/null || echo 000)
    RAVADA_HTTP_CODE=$code
    case "$code" in
      2??|302|303) break ;;
      401|403) return 11 ;;
      000) sleep "$delay" ;;
      *) sleep "$delay" ;;
    esac
  done
  case "$code" in
    2??|302|303) ;;
    401|403) return 11 ;;
    000) return 10 ;;
    *) return 20 ;;
  esac
  if grep -q 'login.*null\|login":null' "$RAVADA_COOKIE" 2>/dev/null; then
    return 11
  fi
  if ! grep -q 'mojolicious' "$RAVADA_COOKIE" 2>/dev/null; then
    return 11
  fi
  return 0
}

# Lines: id|name|status
ravada_list_machines() {
  local base
  base=$(_ravada_base)
  _ravada_curl GET "${base}/list_machines.json" || return $?
  if ! jq -e 'type=="array"' "$RAVADA_JSON" >/dev/null 2>&1; then
    return 12
  fi
  jq -r '.[] | "\(.id)|\(.name)|\(.status // .is_active // .state // "unknown")"' "$RAVADA_JSON"
}

ravada_list_user_machines() {
  local base
  base=$(_ravada_base)
  _ravada_curl GET "${base}/list_machines_user.json" || return $?
  jq -r '.[] | "\(.id)|\(.name)|\(.status // .is_active // .state // "unknown")"' "$RAVADA_JSON" 2>/dev/null
}

ravada_start_machine() {
  local id=$1
  local base
  base=$(_ravada_base)
  # Verified route: GET /machine/start/(:id).(:type)
  _ravada_curl GET "${base}/machine/start/${id}.json"
}

# Download .vv — verified: GET /machine/display/(:driver)/(:id).(#extension)
ravada_download_vv() {
  local id=$1 dest=$2
  local base code
  base=$(_ravada_base)
  for driver in spice spice+tls; do
    code=$(curl -sS -o "$dest" -w '%{http_code}' \
      --connect-timeout 5 --max-time 30 \
      -b "$RAVADA_COOKIE" -c "$RAVADA_COOKIE" \
      "${base}/machine/display/${driver}/${id}.vv" 2>/dev/null || echo 000)
    if [[ "$code" =~ ^2 ]] && grep -q '\[virt-viewer\]' "$dest" 2>/dev/null; then
      return 0
    fi
  done
  return 13
}

ravada_logout() {
  local base
  base=$(_ravada_base)
  _ravada_curl GET "${base}/logout" || true
  rm -f "$RAVADA_COOKIE"
}
