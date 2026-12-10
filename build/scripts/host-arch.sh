#!/bin/bash
# Print Debian-style arch for this host: amd64 | arm64 | …
set -euo pipefail
if command -v dpkg >/dev/null; then
  dpkg --print-architecture
  exit 0
fi
case "$(uname -m)" in
  x86_64) echo amd64 ;;
  aarch64|arm64) echo arm64 ;;
  armv7l|armhf) echo armhf ;;
  *) uname -m ;;
esac
