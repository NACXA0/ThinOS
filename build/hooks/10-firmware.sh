#!/bin/bash
# Keep only Bluetooth firmware listed in /tmp/firmware.bluetooth. Budget enforced later.
set -euo pipefail

FW_SRC=""
for d in /lib/firmware /usr/lib/firmware; do
  if [[ -d "$d" ]]; then FW_SRC="$d"; break; fi
done

if [[ -z "$FW_SRC" ]]; then
  echo "no firmware directory; skip"
  exit 0
fi

LIST=/tmp/firmware.bluetooth
KEEP=/tmp/fw-keep
mkdir -p "$KEEP"

if [[ -f "$LIST" ]]; then
  while IFS= read -r pat || [[ -n "$pat" ]]; do
    [[ -z "$pat" || "$pat" =~ ^# ]] && continue
    # shellcheck disable=SC2086
    (cd "$FW_SRC" && compgen -G "$pat" >/dev/null 2>&1) || continue
    # shellcheck disable=SC2086
    for f in $(cd "$FW_SRC" && compgen -G "$pat"); do
      mkdir -p "$KEEP/$(dirname "$f")"
      cp -a "$FW_SRC/$f" "$KEEP/$f" 2>/dev/null || true
    done
  done <"$LIST"
fi

# Wipe firmware tree and restore only Bluetooth keep-set
find "$FW_SRC" -mindepth 1 -maxdepth 1 -exec rm -rf {} +
if [[ -d "$KEEP" ]] && [[ -n "$(ls -A "$KEEP" 2>/dev/null || true)" ]]; then
  cp -a "$KEEP"/. "$FW_SRC"/
fi

# Guard: refuse WiFi firmware leftovers
if find "$FW_SRC" -iname '*iwlwifi*' -o -iname '*ath10k*' -o -iname '*ath11k*' -o -iname '*rtw88*' 2>/dev/null | grep -q .; then
  echo "ERROR: WiFi firmware leaked into image" >&2
  find "$FW_SRC" -iname '*iwlwifi*' -o -iname '*ath10k*' || true
  exit 1
fi

du -sh "$FW_SRC" || true
echo "10-firmware done"
