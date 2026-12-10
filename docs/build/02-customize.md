# ② 如何自定义

按「改得最多 → 改得最少」排列。改完再 [构建](03-build.md)。

## 站点配置（几乎人人要改）

编辑发布用的 `config.json`（不要把真实口令写进 git）：

- 样例：[`netboot/config.json.example`](../../netboot/config.json.example)  
- 镜像内占位：[`rootfs-overlay/etc/thinos/config.json`](../../rootfs-overlay/etc/thinos/config.json)  
- 字段说明：[../user/configure.md](../user/configure.md)

实验室可用 `scripts/publish-lab.sh` + `scripts/lab.env` 生成线上配置。

## 软件包列表

按目标选择包列表（mmdebstrap `--include`）：

| 文件 | 目标 |
|------|------|
| [`build/packages.amd64`](../../build/packages.amd64) | x86_64 PC |
| [`build/packages.arm64`](../../build/packages.arm64) | 通用 arm64 UEFI |
| [`build/packages.raspi5`](../../build/packages.raspi5) | 树莓派 5（`PLATFORM=raspi5`） |

增删一行都会影响体积与能力；改完务必 `make size` 看是否仍 ≤550MB。

## 镜像内文件与服务

[`rootfs-overlay/`](../../rootfs-overlay/) 会原样覆盖进 rootfs，例如：

- systemd unit、polkit、sudoers  
- initramfs 全内存启动脚本  
- 默认 `/etc/thinos/config.json`

## 界面文案 / 样式（可热更新）

[`ui/gui/data/`](../../ui/gui/data/) → `strings.ui`、`gtk.css`、`manifest.json`  
只改这些时：`make ui`，发布 `thinos-ui.tar` 即可，**不必**重做 squashfs。

## 登录程序与连接逻辑

- GUI：`ui/gui/*.c`（改完要 `make gui` + `make image`）  
- 脚本：`ui/bin/*`、`ui/lib/*`  
- 场景档：`ui/profiles/*.conf`

## 蓝牙固件白名单

[`build/firmware.bluetooth`](../../build/firmware.bluetooth) — 禁止塞入 WiFi 固件；总量 ≤20MB。

## 构建钩子

[`build/hooks/`](../../build/hooks/) — 装包后的定制脚本（用户、清理、内置 UI 等）。高级改动再动这里。
