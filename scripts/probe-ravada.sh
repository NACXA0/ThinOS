#!/bin/bash
# Probe Ravada login endpoints. Requires RAVADA_PASS (and optional RAVADA_USER / RAVADA_BASE).
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ -f "$ROOT/scripts/lab.env" ]]; then
  set -a
  # shellcheck source=/dev/null
  source "$ROOT/scripts/lab.env"
  set +a
fi

: "${RAVADA_PASS:?set RAVADA_PASS}"
RAVADA_USER="${RAVADA_USER:-admin}"
BASE="${RAVADA_BASE:-http://127.0.0.1:8081}"

/usr/sbin/rvd_back --help 2>&1 | head -50 || true
echo '==== users ===='
mysql ravada -e 'SELECT id,name,is_admin FROM users;' 2>&1 || true

echo '==== retry login ===='
COOKIE=/tmp/rj2
rm -f "$COOKIE"
curl -sS -c "$COOKIE" -b "$COOKIE" -X POST \
  --data-urlencode "login=${RAVADA_USER}" \
  --data-urlencode "password=${RAVADA_PASS}" \
  "$BASE/login" -D /tmp/login2.hdr -o /tmp/login2.body
echo "FORM:$(grep -i '^HTTP' /tmp/login2.hdr || true)"
# Do not print cookie jar (may contain session secrets)
curl -sS -c "$COOKIE" -b "$COOKIE" -H 'Content-Type: application/json' \
  -d "{\"login\":\"${RAVADA_USER}\",\"password\":\"${RAVADA_PASS}\"}" \
  "$BASE/login" -o /tmp/login2j.body -w 'JSON:%{http_code}\n'
head -c 200 /tmp/login2j.body; echo

grep -E 'login|/machine' /usr/share/ravada/openapi.yaml 2>/dev/null | head -40 || true
ls /usr/share/ravada 2>/dev/null | head || true
echo PROBE_DONE
