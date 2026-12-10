#!/bin/bash
# Invoked inside chroot after overlay/ui/hooks are staged under /tmp.
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
export THINOS_VERSION="${THINOS_VERSION:-0.1.0}"

if [[ -d /tmp/overlay ]]; then
  cp -a /tmp/overlay/. /
fi
if [[ -d /tmp/thinos-ui-src ]]; then
  :
fi
# firmware list already at /tmp/firmware.bluetooth if copied as file

bash /tmp/thinos-hooks/00-base.sh
bash /tmp/thinos-hooks/10-firmware.sh
bash /tmp/thinos-hooks/20-locale.sh
bash /tmp/thinos-hooks/30-services.sh
bash /tmp/thinos-hooks/40-ui-builtin.sh
bash /tmp/thinos-hooks/90-cleanup.sh
echo "run-all done"
