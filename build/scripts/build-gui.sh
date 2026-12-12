#!/bin/bash
# Build thinos-gui inside an isolated mmdebstrap + nspawn/chroot.
set -euo pipefail

REPO=${1:?repo}
OUT=${2:?out}
DISTRO=${3:-trixie}
MIRROR=${4:-http://deb.debian.org/debian}
ARCH=${5:-}
if [[ -z "$ARCH" ]]; then
  ARCH=$(bash "$REPO/build/scripts/host-arch.sh")
fi
ROOT="$OUT/gui-buildroot-$ARCH"
# Not under /tmp — systemd-nspawn uses a private tmpfs there.
SRC_IN_ROOT=/opt/thinos-gui-src

mkdir -p "$OUT"

if [[ -x "$OUT/thinos-gui" ]]; then
  newest_src=$(find "$REPO/ui/gui" -type f \( -name '*.c' -o -name '*.h' -o -name 'Makefile' \) -printf '%T@\n' 2>/dev/null | sort -n | tail -1)
  bin_mtime=$(stat -c '%Y' "$OUT/thinos-gui" 2>/dev/null || echo 0)
  if [[ -n "$newest_src" ]] && awk "BEGIN {exit !($bin_mtime > $newest_src)}"; then
    if [[ -f "$OUT/thinos-gui.arch" ]] && [[ "$(cat "$OUT/thinos-gui.arch")" == "$ARCH" ]]; then
      echo "thinos-gui up to date ($ARCH)"
      exit 0
    fi
  fi
fi

need_bootstrap=0
if [[ ! -d "$ROOT/usr" ]]; then
  need_bootstrap=1
fi

if (( need_bootstrap == 1 )); then
  echo "Bootstrapping GUI build root ($DISTRO/$ARCH)…"
  rm -rf "$ROOT"
  mkdir -p "$ROOT"
  mmdebstrap --variant=minbase --mode=root --architectures="$ARCH" \
    --include=build-essential,pkg-config,libgtk-3-dev,libx11-dev,libxss-dev,libcairo2-dev,fonts-wqy-microhei,fontconfig,ca-certificates \
    --aptopt='APT::Install-Recommends "false"' \
    "$DISTRO" "$ROOT" "$MIRROR"
fi

rm -rf "$ROOT$SRC_IN_ROOT"
mkdir -p "$ROOT$SRC_IN_ROOT"
cp -a "$REPO/ui/gui/." "$ROOT$SRC_IN_ROOT/"

if command -v systemd-nspawn >/dev/null; then
  systemd-nspawn -D "$ROOT" --bind-ro=/etc/resolv.conf \
    bash -lc "cd $SRC_IN_ROOT && make clean all"
else
  echo "systemd-nspawn missing; compiling in chroot" >&2
  chroot "$ROOT" bash -lc "cd $SRC_IN_ROOT && make clean all"
fi

cp -f "$ROOT$SRC_IN_ROOT/thinos-gui" "$OUT/thinos-gui"
chmod 755 "$OUT/thinos-gui"
echo "$ARCH" >"$OUT/thinos-gui.arch"
( cd "$OUT" && sha256sum thinos-gui > thinos-gui.sha256 )
echo "Built $(sha256sum "$OUT/thinos-gui") arch=$ARCH"
