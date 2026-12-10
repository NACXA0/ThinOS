#!/bin/bash
# Follow-up Ravada route probe. Requires RAVADA_PASS.
set -uo pipefail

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
COOKIE=/tmp/rj.ok
LOG=/tmp/m0-spike2.log
: >"$LOG"
log(){ echo "$*" | tee -a "$LOG"; }

rm -f "$COOKIE"
code=$(curl -sS -o /tmp/l.body -w '%{http_code}' -c "$COOKIE" -b "$COOKIE" \
  -X POST --data-urlencode "login=${USER}" --data-urlencode "password=${PASS}" \
  "$BASE/login" || echo 000)
log "LOGIN=$code"

for path in \
  /list_machines.json \
  /machine/list.json \
  /list_bases.json \
  /list_users.json \
  /list_machines_user.json \
  /list_machines_user \
  /user.json \
  /ws/list_machines_user \
  /machine/info/1.json
do
  code=$(curl -sS -o /tmp/b -w '%{http_code}' -b "$COOKIE" -c "$COOKIE" "$BASE$path" || echo 000)
  size=$(wc -c </tmp/b | tr -d ' ')
  log "GET $path -> $code (${size}b)"
  if [[ "$code" == 200 || "$code" == 101 ]]; then
    head -c 400 /tmp/b >>"$LOG"; echo >>"$LOG"
  fi
done

log "=== rvd_front routes ==="
grep -nE '\$r->(get|post|websocket)|->get\(|->post\(' /usr/sbin/rvd_front 2>/dev/null | head -120 >>"$LOG" || true
grep -nE "get '|post '|websocket '" /usr/sbin/rvd_front 2>/dev/null | head -120 >>"$LOG" || true

log "M0_SPIKE2_DONE see $LOG"
cat "$LOG"
