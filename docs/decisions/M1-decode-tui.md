# M1 — 解码路径与中文 TUI

日期：2026-12-10（初版，待真机码流补测）

## 解码（镜像决策）

当前镜像已包含：

- `gstreamer1.0-libav` + plugins-base/good
- `mesa-va-drivers` + `vainfo`（为后续硬解预留，约计入 spice 栈）

**阶段结论：** P0 先以 libav 软解交付；媒体档用 `streaming-video=all`。若低端机 H.265 掉帧，再强制媒体档 H.264 或确认 VA-API 驱动可用后打开。

待测表（在会话建立后补）：

| 编码 | 插件 | CPU% | 帧率 | 结论 |
|------|------|------|------|------|
| H.264 | libav | | | |
| H.265 | libav | | | |
| H.265 | VA-API | | | |

## 中文界面（已由 M2 替换）

原 TUI（fbterm + whiptail）已改为 GTK3 GUI（见 [M2-gtk3-gui.md](M2-gtk3-gui.md)）。镜像保留 `fonts-wqy-microhei`；X/GUI 失败时走纯 shell 文本登录降级，不再依赖 whiptail。

## 体积实绩（本次构建）

```
squashfs_mb=411
kernel_mb=156
spice_mb=45
firmware_mb=1
```

均在红线内（≤550 / 固件≤20）。
