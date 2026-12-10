# ① 准备：下载 Debian 之后做什么

ThinOS **不从 Debian ISO 直接改装**，而是用 `mmdebstrap` 从 Debian 软件源组装 rootfs。  
因此「Debian 原镜像」主要用于：**安装构建机 / 实验室 VM**，不是把 ISO 改名发给用户。

## 1. 准备构建机

### amd64（默认，已验证）

- Debian 13（trixie）物理机或虚拟机，磁盘 **ext4**  
- 不要把仓库放在 Windows 共享文件夹 / 9P 上  
- 同机测 Ravada 时再开 KVM  

用 [`upstream/`](../../upstream/) 里的 netinst ISO 安装即可。

### arm64 / 树莓派 5

- 推荐：**Raspi 5 本机** + RaspiOS（Debian 系）或 Debian 13 arm64  
- 同样使用 ext4 本地盘存放仓库  
- 详见 **[05-arm-raspi.md](05-arm-raspi.md)**

## 2. 把上游文件放到仓库

```text
ThinOS/
└── upstream/
    ├── debian-13.8.0-amd64-netinst.iso   # 装 lab / 构建机
    ├── debian-13-nocloud-amd64.qcow2     # 可选：测试桌面 VM
    └── ravada_*.deb                     # 可选：实验室 VDI
```

说明与下载链接：[upstream/README.md](../../upstream/README.md)。

## 3. 安装构建依赖

```bash
sudo apt update
sudo apt install mmdebstrap squashfs-tools xorriso shellcheck git jq curl \
  systemd-container ca-certificates parted dosfstools gdisk
```

树莓派上构建 SD 镜像时，上述 `parted` / `dosfstools` 为必需。

## 4. 拿到 ThinOS 源码

```bash
git clone <你的仓库 URL> ~/thinos
cd ~/thinos
```

Windows 上改代码时，用 `scripts/sync-to-lab.ps1` 同步到构建机（先配置 `scripts/lab.env`）。

## 5. 接下来

- 要改 VDI 地址、软件包、界面 → [02-customize.md](02-customize.md)  
- 配置已妥，直接出包 → [03-build.md](03-build.md)  
