#!/bin/bash
set -euo pipefail
export PATH="$HOME/bin:$PATH"
cd "$HOME/thinos"
bash tests/check-config-merge.sh
bash tests/check-profiles.sh
bash tests/check-ui-fallback.sh
echo ALL_UNIT_CHECKS_OK
