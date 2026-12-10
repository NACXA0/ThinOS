#!/bin/bash
# Fake ravada-connect for GUI state-machine walks without Ravada.
# Usage: THINOS_CONNECT=./tests/fake-connect.sh FAKE_SCRIPT=auth_fail|no_machines|start_hang|ok|reconnect_auth thinos-gui
set -euo pipefail

SCRIPT=${FAKE_SCRIPT:-ok}
proto() { [[ -e /proc/self/fd/3 ]] && printf '%s\n' "$*" >&3 || true; }

# Drain password fd if present
for a in "$@"; do :; done
pass_fd=""
user=""
while [[ $# -gt 0 ]]; do
  case "$1" in
    --pass-fd) pass_fd=$2; shift 2 ;;
    --user) user=$2; shift 2 ;;
    *) shift ;;
  esac
done
if [[ -n "$pass_fd" ]]; then
  cat <&"$pass_fd" >/dev/null || true
fi

case "$SCRIPT" in
  auth_fail)
    proto "PHASE 1 auth"
    sleep 0.2
    proto "RESULT 1 AUTH_FAIL"
    echo "AUTH_FAIL"
    exit 11
    ;;
  no_machines)
    proto "PHASE 1 auth"
    proto "PHASE 1 machines"
    proto "RESULT 1 NO_MACHINES"
    echo "NO_MACHINES"
    exit 13
    ;;
  start_hang)
    proto "PHASE 1 auth"
    proto "PHASE 1 machines"
    proto "PHASE 1 start"
    # Heartbeat > 60s silence window for 90s
    for _ in $(seq 1 6); do
      sleep 15
      proto "PHASE 1 start"
    done
    proto "PHASE 1 display"
    echo "/tmp/fake.vv"
    echo "OK"
    proto "RESULT 1 OK"
    exit 0
    ;;
  reconnect_auth)
    proto "PHASE 1 auth"
    proto "RESULT 1 AUTH_FAIL"
    echo "AUTH_FAIL"
    exit 11
    ;;
  ok|*)
    proto "PHASE 1 auth"
    sleep 0.1
    proto "PHASE 1 machines"
    sleep 0.1
    proto "PHASE 1 start"
    sleep 0.1
    proto "PHASE 1 display"
    mkdir -p /run/thinos
    cat >/run/thinos/session.vv <<'EOF'
[virt-viewer]
type=spice
host=127.0.0.1
port=5900
EOF
    echo "/run/thinos/session.vv"
    proto "RESULT 1 OK"
    echo "OK"
    exit 0
    ;;
esac
