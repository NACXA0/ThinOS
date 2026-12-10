#!/bin/sh
# Optional SSH_ASKPASS helper. Reads LAB_PASS from the environment only.
# Never hardcode credentials here.
if [ -z "${LAB_PASS:-}" ]; then
  echo "askpass: LAB_PASS is not set" >&2
  exit 1
fi
printf '%s\n' "$LAB_PASS"
