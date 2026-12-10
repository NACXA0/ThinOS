#!/bin/bash
# M0: probe Ravada login / list / start / vv endpoints.
# Requires RAVADA_PASS (optional RAVADA_BASE / RAVADA_USER).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$ROOT/scripts/lab.env" ]]; then
  set -a
  # shellcheck source=/dev/null
  source "$ROOT/scripts/lab.env"
  set +a
fi

: "${RAVADA_PASS:?set RAVADA_PASS}"
BASE="${RAVADA_BASE:-http://127.0.0.1:8081}"
USER="${RAVADA_USER:-admin}"
PASS="$RAVADA_PASS"
COOKIE=/tmp/ravada.m0.cookie
OUT=/tmp/ravada.m0
rm -f "$COOKIE"
mkdir -p "$OUT"

log() { echo "$*" | tee -a "$OUT/log.txt"; }

log "BASE=$BASE USER=$USER"
log "=== LOGIN form ==="
code=$(curl -sS -o "$OUT/login.body" -w '%{http_code}' -c "$COOKIE" -b "$COOKIE" \
  -X POST --data-urlencode "login=${USER}" --data-urlencode "password=${PASS}" \
  "$BASE/login" -D "$OUT/login.hdr" || echo 000)
log "login form HTTP=$code"
head -20 "$OUT/login.hdr" | tee -a "$OUT/log.txt" || true

log "=== LOGIN json ==="
code=$(curl -sS -o "$OUT/login.json.body" -w '%{http_code}' -c "$COOKIE" -b "$COOKIE" \
  -H 'Content-Type: application/json' \
  -d "{\"login\":\"$USER\",\"password\":\"$PASS\"}" \
  "$BASE/login" -D "$OUT/login.json.hdr" || echo 000)
log "login json HTTP=$code"

for path in /machine/list.json /list_machines.json /machines.json /user.json /ws/list_machines_user; do
  code=$(curl -sS -o "$OUT/list.body" -w '%{http_code}' -b "$COOKIE" -c "$COOKIE" \
    "$BASE$path" || echo 000)
  log "GET $path -> $code"
  if [[ "$code" =~ ^2 ]]; then
    head -c 400 "$OUT/list.body" | tee -a "$OUT/log.txt"; echo | tee -a "$OUT/log.txt"
  fi
done

code=$(curl -sS -L -o "$OUT/login2.body" -w '%{http_code}' -c "$COOKIE" -b "$COOKIE" \
  -X POST --data-urlencode "login=${USER}" --data-urlencode "password=${PASS}" \
  "$BASE/login" || echo 000)
log "login -L HTTP=$code"

log "COOKIES: (redacted; file at $COOKIE)"
ss -lntp | grep -E '8081|3000|80' | tee -a "$OUT/log.txt" || true

log "M0_SPIKE_DONE see $OUT/log.txt"
cat "$OUT/log.txt"
