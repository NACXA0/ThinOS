# ③ 如何构建

在 Debian 13 构建机、仓库根目录执行：

```bash
cd ~/thinos
# amd64（默认）
sudo make gui image ui media check

# 或一次做完
sudo make all

# 树莓派 5（在 aarch64 构建机上）
sudo make all PLATFORM=raspi5
```

## 产物在哪？

全部写入 **[`dist/`](../../dist/)**：

```text
dist/
├── thinos-0.1.0-amd64.squashfs        ← 系统本体（或 *-arm64.squashfs）
├── thinos-0.1.0-amd64-install.iso     ← PC 安装 ISO
├── thinos-0.1.0-amd64-usb.img         ← PC U 盘镜像
├── thinos-0.1.0-raspi5.img            ← Pi 5 SD/USB 镜像（PLATFORM=raspi5）
├── MD5SUMS / SHA256SUMS
├── thinos-ui.tar (+ .sha256)
└── size-report.txt
```

用户侧：[../user/media.md](../user/media.md)、[../release/v0.1.md](../release/v0.1.md)  
ARM / Pi：[05-arm-raspi.md](05-arm-raspi.md)

## 常用目标

| 命令 | 作用 |
|------|------|
| `make gui` | 按 `ARCH` 编译登录界面 |
| `make image` | 组装 rootfs → squashfs |
| `make media` | PC：ISO+USB；`PLATFORM=raspi5`：SD 镜像 |
| `make ui` | 只打包文案 tar |
| `make checksums` | 刷新 MD5/SHA256 |
| `make size` / `make check` / `make clean` | 体积 / 冒烟 / 清理 |

## 体积红线

- squashfs ≤ **550MB**  
- 蓝牙固件 ≤ **20MB**  

超标不要强行发布，先按 [02-customize.md](02-customize.md) 减包。

## 下一步

[04-publish.md](04-publish.md) — 拷到网启或做成下载包。
