#!/usr/bin/env bash
# Offline gate: admin sidebar IA matches screen-map (no 安全; fixed label set)
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/.." && pwd)
LABELS="$ROOT/tests/admin-ia.labels"
MAP="$ROOT/docs/design/screen-map.md"
GUI="$ROOT/ui/gui"

echo "== check-admin-ia =="

[[ -f "$LABELS" ]] || { echo "MISSING $LABELS"; exit 1; }
[[ -f "$MAP" ]] || { echo "MISSING $MAP"; exit 1; }

# Every required label must appear in screen-map.md
while IFS= read -r label || [[ -n "$label" ]]; do
  label=${label%$'\r'}
  [[ -z "$label" ]] && continue
  if ! grep -qF "$label" "$MAP"; then
    echo "FAIL screen-map missing label: $label"
    exit 1
  fi
done <"$LABELS"
echo "OK screen-map covers admin-ia.labels"

# Forbidden nav label
if grep -nE 'gtk_label_new\("安全"\)|gtk_notebook_append_page\([^,]+,\s*[^,]+,\s*gtk_label_new\("安全"\)' \
  "$GUI"/*.c "$GUI"/*.h 2>/dev/null; then
  echo "FAIL source still exposes 安全 as a notebook/nav label"
  exit 1
fi

# If an explicit ADMIN_NAV / sidebar label table exists, it must match labels file exactly
nav_file=""
for cand in "$GUI/admin_nav.h" "$GUI/admin_ia.h" "$GUI/data/admin-ia.labels"; do
  [[ -f "$cand" ]] && nav_file="$cand" && break
done

if [[ -n "$nav_file" ]]; then
  # Extract quoted Chinese/ASCII labels from C string literals, or plain lines
  got=$(mktemp)
  if [[ "$nav_file" == *.labels ]]; then
    grep -v '^[[:space:]]*$' "$nav_file" | sed 's/\r$//' >"$got"
  else
    grep -oE '"[^"]+"' "$nav_file" | tr -d '"' | grep -vE '^(ADMIN|NAV|IA|SIDEBAR)' >"$got" || true
  fi
  # Working copies on Windows may be CRLF (core.autocrlf). Compare labels only.
  labels_cmp=$(mktemp)
  sed 's/\r$//' "$LABELS" >"$labels_cmp"
  sed 's/\r$//' "$got" >"$got.n" && mv "$got.n" "$got"
  if ! diff -u "$labels_cmp" "$got"; then
    echo "FAIL $nav_file does not match tests/admin-ia.labels"
    rm -f "$got" "$labels_cmp"
    exit 1
  fi
  rm -f "$got" "$labels_cmp"
  echo "OK $nav_file matches admin-ia.labels"
else
  echo "NOTE no admin_nav table yet — Build must add Stack sidebar matching admin-ia.labels"
fi

# Soft warn: legacy Notebook tab set still present (expected until b1)
if grep -q 'gtk_notebook_append_page' "$GUI/admin.c" 2>/dev/null; then
  echo "WARN admin.c still uses GtkNotebook — replace with sidebar+Stack in Build (b1)"
fi

echo "OK check-admin-ia"
