# `dist/` — ThinOS 成品

这里是**给用户使用的交付物**目录（构建输出也写到这里）。

| 文件 | 说明 |
|------|------|
| **`thinos-*-amd64-install.iso`** | PC 可启动安装 / 体验 ISO |
| **`thinos-*-amd64-usb.img`** | PC U 盘整盘镜像 |
| **`thinos-*-raspi5.img`** | 树莓派 5 SD/USB 镜像（`PLATFORM=raspi5`） |
| `thinos-*-amd64.squashfs` / `*-arm64.squashfs` | 系统本体 |
| `thinos-ui.tar` (+ `.sha256`) | 界面文案包 |
| **`MD5SUMS`** / `SHA256SUMS` | 可选完整性校验 |
| `size-report.txt` | 体积报告 |

使用说明（下载、RustFS、校验、写盘）：  
→ [docs/user/media.md](../docs/user/media.md) · [docs/release/v0.1.md](../docs/release/v0.1.md)

自构建：`sudo make image media`（见 [docs/build/](../docs/build/)）。大文件不入库，本目录在 git 中通常只保留本说明。
