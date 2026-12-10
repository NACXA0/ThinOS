#!/bin/bash
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive

sed -i 's/^# *zh_CN.UTF-8 UTF-8/zh_CN.UTF-8 UTF-8/' /etc/locale.gen || true
sed -i 's/^# *C.UTF-8 UTF-8/C.UTF-8 UTF-8/' /etc/locale.gen || true
grep -q '^zh_CN.UTF-8 UTF-8' /etc/locale.gen || echo 'zh_CN.UTF-8 UTF-8' >>/etc/locale.gen
grep -q '^C.UTF-8 UTF-8' /etc/locale.gen || echo 'C.UTF-8 UTF-8' >>/etc/locale.gen
locale-gen
update-locale LANG=zh_CN.UTF-8 LC_ALL=zh_CN.UTF-8

cat >/etc/default/locale <<'EOF'
LANG=zh_CN.UTF-8
LC_ALL=zh_CN.UTF-8
EOF

# Timezone default Asia/Shanghai; runtime config may override
ln -sf /usr/share/zoneinfo/Asia/Shanghai /etc/localtime
echo Asia/Shanghai >/etc/timezone

echo "20-locale done"
