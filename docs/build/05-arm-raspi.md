# ARM / 树莓派 5 自构建

## 结论先说

| 问题 | 答案 |
|------|------|
| 能否在 ARM 上自构建？ | **可以**（推荐在 **aarch64 本机**，如 Raspi 5 + Debian 13 / RaspiOS） |
| 能否构建出在 Raspi 5 上跑的系统？ | **可以（脚手架已就绪）**：`PLATFORM=raspi5` 产出 SD 镜像 |
| 现在成熟度 | **实验性**：amd64 路径已在 lab 验证；arm64/raspi5 链条与脚本已接通，需在真机上验收 |

ThinOS 的核心是 `mmdebstrap` 组装的 **squashfs + 登录 GUI + SPICE 客户端**。架构差异主要在：**内核、启动固件、安装介质格式**。

---

## 推荐：在 Raspi 5 本机构建（原生 aarch64）

RaspiOS（Debian 系）或纯 Debian 13 arm64 均可作为构建机。

### 1. 依赖

```bash
sudo apt update
sudo apt install mmdebstrap squashfs-tools xorriso shellcheck git jq curl \
  systemd-container ca-certificates parted dosfstools gdisk
```

仓库放在本机存储（SD/NVMe），**不要**放网络共享慢盘。

### 2. 构建可在 Pi 上启动的镜像

```bash
cd ~/thinos
# GUI + squashfs + Raspi SD 镜像
sudo make all PLATFORM=raspi5
```

产物：

| 文件 | 用途 |
|------|------|
| `dist/thinos-0.1.0-arm64.squashfs` | 系统本体 |
| `dist/thinos-0.1.0-raspi5.img` | 写入 TF 卡 / USB 的启动盘 |
| `MD5SUMS` | 可选校验 |

写入 TF 卡（**确认设备名**）：

```bash
lsblk
sudo dd if=dist/thinos-0.1.0-raspi5.img of=/dev/sdX bs=4M status=progress oflag=sync
```

### 3. 可选：使用树莓派官方内核（更贴 Pi 5）

默认镜像使用 Debian 的 `linux-image-arm64` + `raspi-firmware`。若需官方 `linux-image-rpi-2712`：

```bash
sudo make image media PLATFORM=raspi5 RPI_KERNEL=rpi
```

会调用 `build/scripts/raspi-apt.sh`，从 Raspberry Pi 软件源安装内核（需能访问 `archive.raspberrypi.com`）。可用环境变量覆盖：

```bash
export RPI_MIRROR=https://archive.raspberrypi.com/debian/
export RPI_SUITE=bookworm   # 按当前 Raspi 源调整
```

---

## 通用 arm64（非树莓派、UEFI 板）

```bash
sudo make all ARCH=arm64 PLATFORM=generic
```

使用 `build/packages.arm64`，介质为 **GRUB arm64-efi** 的 ISO / USB 镜像（适用于部分 UEFI ARM 机器，**不是** Raspi 启动方式）。

---

## 在 amd64 上交叉构建 arm64？

技术上可用 `qemu-user-static` + `binfmt` 做 `ARCH=arm64` 的 mmdebstrap，但：

- 慢、易踩 qemu 边角  
- Raspi 固件/内核集成更适合在 **Pi 本机**验证  

当前文档与脚本**优先支持原生 aarch64 构建**；交叉构建不作默认路径。

---

## 包列表与脚本位置

| 路径 | 作用 |
|------|------|
| `build/packages.arm64` | 通用 arm64 |
| `build/packages.raspi5` | Pi 5（含 `raspi-firmware`） |
| `build/scripts/build-gui.sh` | 按 `ARCH` 编 GUI |
| `build/scripts/build-raspi-image.sh` | 打 SD 镜像 |
| `build/scripts/raspi-apt.sh` | 可选官方内核 |
| `Makefile` `PLATFORM=raspi5` | 一键切换 |

---

## 已知限制（验收前请知情）

1. **显示 / GPU**：Pi 上 Xorg + SPICE 性能与驱动组合需真机调；默认开启 `vc4-kms-v3d` overlay。  
2. **固件体积红线**：仍禁止塞入 WiFi 固件；Pi 蓝牙固件路径若超预算需裁剪。  
3. **装机到本机 eMMC/NVMe**：`thinos-install` 当前偏 x86 GRUB；Pi 上长期安装流程待后续补齐（先用 SD 镜像启动体验）。  
4. **内存**：全内存 squashfs 建议 Pi 5 **≥4GB**（与 amd64 同样的约 2GB 可用内存门槛）。

验收建议：先 `PLATFORM=raspi5` 出盘 → 串口/`hdmi` 看到登录界面 → 再测 SPICE 连 Ravada。
