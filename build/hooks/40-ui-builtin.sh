#!/bin/bash
# Install builtin UI scripts + prebuilt thinos-gui + share/gui data.
set -euo pipefail

SRC=/tmp/thinos-ui-src
DST=/usr/local/thinos
GUI_PREBUILT=/tmp/thinos-gui-bin/thinos-gui

if [[ -d "$SRC" ]]; then
  mkdir -p "$DST"/{bin,lib,profiles,share/gui}
  # Scripts and libs (not the C tree as runtime)
  cp -a "$SRC"/bin/. "$DST"/bin/
  cp -a "$SRC"/lib/. "$DST"/lib/
  cp -a "$SRC"/profiles/. "$DST"/profiles/ 2>/dev/null || true
  if [[ -d "$SRC/gui/data" ]]; then
    cp -a "$SRC"/gui/data/. "$DST"/share/gui/
  fi
fi

if [[ -x "$GUI_PREBUILT" ]]; then
  install -m 755 "$GUI_PREBUILT" "$DST/bin/thinos-gui"
else
  echo "WARNING: prebuilt thinos-gui missing" >&2
fi

chmod 755 "$DST"/bin/* 2>/dev/null || true
find "$DST"/lib -name '*.sh' -exec chmod 644 {} + 2>/dev/null || true

cat >/usr/local/bin/thinos-login <<'EOF'
#!/bin/bash
exec /usr/local/thinos/bin/thinos-login "$@"
EOF
chmod 755 /usr/local/bin/thinos-login
for b in ravada-connect admin-panel thinos-install thinos-bt-pair thinos-fetch-config \
  thinos-set-hostname thinos-exit-session thinos-gui thinos-net thinos-audio \
  thinos-display thinos-locale thinos-time thinos-power; do
  [[ -e "$DST/bin/$b" ]] && ln -sfn "$DST/bin/$b" /usr/local/bin/$b
done
if [[ -f /etc/sudoers.d/thinos-admin-helpers ]]; then
  chmod 440 /etc/sudoers.d/thinos-admin-helpers
fi

echo "builtin" >/etc/thinos/ui-source
date -u +%Y-%m-%dT%H:%M:%SZ >/etc/thinos/ui-builtin-stamp

# openbox minimal rc
mkdir -p /etc/xdg/openbox
cat >/etc/xdg/openbox/rc.xml <<'EOF'
<?xml version="1.0" encoding="UTF-8"?>
<openbox_config xmlns="http://openbox.org/3.4/rc">
  <resistance><strength>10</strength><screen_edge_strength>20</screen_edge_strength></resistance>
  <focus><focusNew>yes</focusNew><followMouse>no</followMouse></focus>
  <theme><name>Clearlooks</name><titleLayout>NLIMC</titleLayout></theme>
  <desktops><number>1</number><firstdesk>1</firstdesk></desktops>
  <keyboard>
    <keybind key="C-A-BackSpace"><action name="Execute"><command>/usr/local/thinos/bin/thinos-exit-session</command></action></keybind>
    <keybind key="C-A-Delete"><action name="Execute"><command>/usr/local/thinos/bin/thinos-exit-session</command></action></keybind>
  </keyboard>
  <mouse>
    <context name="Desktop"><mousebind button="Right" action="Press"></mousebind></context>
  </mouse>
  <menu></menu>
  <applications>
    <application class="*"><maximized>yes</maximized><decor>no</decor></application>
  </applications>
</openbox_config>
EOF

# sudoers + polkit from overlay should already be copied; fix perms
if [[ -f /etc/sudoers.d/thinos-install ]]; then
  chmod 440 /etc/sudoers.d/thinos-install
fi

echo "40-ui-builtin done"
