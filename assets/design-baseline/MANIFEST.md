# Design baseline manifest

Source of truth: Penpot file **GNOME-Components** (`localhost:9001`).
Exported PNGs live under this directory; Build Mode must use only these git files
(not a live Penpot session).

## `1080/` — full screens & admin windows

| File | Penpot shape | Notes |
|------|--------------|-------|
| `login.png` | 屏 · 登录 / 画面 1920×1080 | Status band + login card + 电源 |
| `login-fail.png` | 屏 · 登录失败 / 画面 1920×1080 | Error banner on card |
| `splash.png` | 屏 · 启动闪屏 / 画面 1920×1080 | |
| `error.png` | 屏 · 错误 / 画面 1920×1080 | Full-screen error |
| `lock.png` | 屏 · 锁屏 / 画面 1920×1080 | |
| `power-menu.png` | 屏 · 电源菜单 / 画面 1920×1080 | |
| `admin.png` | 屏 · 管理面板 / 画面 1920×1080 | Host frame with 连接 |
| `select-vm.png` | 屏 · 选择虚拟机 / 画面 1920×1080 | |
| `flow.png` | 屏 · 流程 / 画面 1920×1080 | Flow overview |
| `admin-connect.png` | 管理窗口 · 连接 | |
| `admin-network.png` | 管理窗口 · 网络 | |
| `admin-usb.png` | 管理窗口 · USB | Single-row devices; policy copy right-aligned |
| `admin-bluetooth.png` | 管理窗口 · 蓝牙 | Green icons; no status dots |
| `admin-sound.png` | 管理窗口 · 声音 | Mic VU |
| `admin-display.png` | 管理窗口 · 画面 | Dropdowns + quality tiers |
| `admin-language.png` | 管理窗口 · 语言与输入 | |
| `admin-power.png` | 管理窗口 · 电源 | |
| `admin-performance.png` | 管理窗口 · 性能 | |
| `admin-about.png` | 管理窗口 · 关于 | |
| `dialog-power-shutdown.png` | 确认 · 关机（含 VDI） | 关机(59s) + 取消 |
| `dialog-bt-remove.png` | 确认 · 移除蓝牙设备 | |
| `dialog-error-log.png` | 错误对话框 · 日志 | Large log + bottom actions |
| `dialog-host-shutdown.png` | 确认 · 主机关机 | |
| `dialog-host-reboot.png` | 确认 · 主机重启 | |

## `qs/` — quick settings

| File | Penpot shape |
|------|--------------|
| `quick-settings-on.png` | 组件 · 状态带 / 快捷设置 / 开 |
| `quick-settings-off.png` | 组件 · 状态带 / 快捷设置 / 关 |
| `login-qs.png` | 屏 · 登录 / 快捷设置 (may be collapsed in-frame) |

IA note: admin sidebar has **no 安全** group and **no sidebar footer**.
