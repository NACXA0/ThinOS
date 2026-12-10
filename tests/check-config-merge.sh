#!/bin/bash
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

export THINOS_ETC=$TMP/etc THINOS_STATE=$TMP/state THINOS_RUN=$TMP/run THINOS_ROOT=$TMP
mkdir -p "$THINOS_ETC" "$THINOS_STATE" "$THINOS_RUN"
# shellcheck disable=SC1091
source "$ROOT/ui/lib/config.sh"

cat >"$BUILTIN_CFG" <<'EOF'
{"ravada_url":"http://builtin","default_profile":"office","support_contact":"help"}
EOF
cat >"$GLOBAL_CACHE" <<'EOF'
{"ravada_url":"http://global","idle_minutes":20}
EOF
cat >"$MAC_CACHE" <<'EOF'
{"default_profile":"media"}
EOF
merge_configs
got=$(jq -r '.ravada_url' "$MERGED_CFG")
[[ "$got" == "http://global" ]] || { echo "FAIL global override $got"; exit 1; }
got=$(jq -r '.default_profile' "$MERGED_CFG")
[[ "$got" == "media" ]] || { echo "FAIL mac override $got"; exit 1; }
got=$(jq -r '.idle_minutes' "$MERGED_CFG")
[[ "$got" == "20" ]] || { echo "FAIL idle $got"; exit 1; }

# Bad JSON mac → ignore
echo 'NOT JSON' >"$MAC_CACHE"
merge_configs
got=$(jq -r '.default_profile' "$MERGED_CFG")
[[ "$got" == "office" ]] || { echo "FAIL bad mac fallback $got"; exit 1; }

echo "OK check-config-merge"
