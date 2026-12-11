# ThinOS 0.1.0 发布说明

**发布日期：** 2026-12-11  
**版本：** `0.1.0`（amd64）  
**构建根文件系统日期：** `2026-12-11T08:02:54Z`  
**口号：** 开机，即桌面。

面向教室、办公大厅、营业厅与呼叫中心的瘦客户机系统：中文登录界面一键进入 Ravada 云桌面，支持网启 / ISO / U 盘三种介质，默认全内存运行。

用户向导与截图介绍见 [docs/release/v0.1.md](docs/release/v0.1.md)。本文记录本版交付物、校验值与验收结论。

---

## 交付物

路径均相对仓库 `dist/`（或实验室发布目录 `/var/www/thinos/`）。

| 文件 | 说明 | 约大小 |
|------|------|--------|
| `thinos-0.1.0-amd64-install.iso` | UEFI 安装 / 体验 ISO（卷标 `THINOSISO`） | 485 MiB |
| `thinos-0.1.0-amd64-usb.img` | GPT + ESP 整盘 U 盘镜像（稀疏分配约 1.5 GiB） | 内容约 482 MiB |
| `thinos-0.1.0-amd64.squashfs` | 系统本体（zstd） | 411 MiB |
| `thinos-ui.tar` (+ `.sha256`) | 界面资源包 | 20 KiB |
| `thinos-gui` (+ `.sha256`) | GTK3 登录 / 管理界面二进制 | 274 KiB |
| `MD5SUMS` / `SHA256SUMS` | 完整性校验清单 | — |
| `size-report.txt` | 体积分解报告 | — |

### SHA256（本版）

```
a091d4609dcaea016de3b9a3a4ad0d93bb7e746aba77418013bb5cc8a15670f5  thinos-0.1.0-amd64-install.iso
3187b63c986a9ef925a81f2beb2a921613464bfd91e67aef28661065a33e6698  thinos-0.1.0-amd64-usb.img
7c833f5894f66a250c134eef292d5a6e491cfad857830a9183d7e87dbe78e68a  thinos-0.1.0-amd64.squashfs
67f4d3de0a405b7a5605ed5273c8989727ecd6626346e5b1797a21f03cff39c2  thinos-ui.tar
```

校验示例：

```bash
sha256sum -c SHA256SUMS
# 或
md5sum -c MD5SUMS
```

下载、写盘与网启步骤：[docs/user/media.md](docs/user/media.md) · [docs/user/quickstart.md](docs/user/quickstart.md)

---

## 本版能力摘要

- **Ravada VDI**：登录后连接云桌面；多台虚拟机时磁贴选择
- **介质**：网启 squashfs、可启动 ISO、可写 U 盘镜像
- **全内存 live**：squashfs 拷入 RAM + overlay；公共终端断电不留痕
- **GTK3 中文 UI**：登录、锁屏、电源、错误页；管理面板侧栏 10 项（连接 / 网络 / USB / 蓝牙 / 声音 / 画面 / 语言与输入 / 电源 / 性能 / 关于）
- **设计对齐**：Penpot 基线在 `assets/design-baseline/`；门禁脚本接入 `make check`
- **场景档位**：办公 / 媒体 / 弱网（由配置与连接层切换）

界面与 IA 对照：[docs/design/screen-map.md](docs/design/screen-map.md) · [docs/design/penpot-acceptance.md](docs/design/penpot-acceptance.md)

---

## 体积门禁

| 指标 | 本版 | 上限 |
|------|------|------|
| squashfs | **411 MB** | 550 MB |
| 蓝牙相关 firmware | **1 MB** | 20 MB |

摘自 `dist/size-report.txt`（`generated_at=2026-12-11T08:03:18Z`）。

---

## 运行要求

| 项 | 建议 |
|----|------|
| 架构 | x86_64（amd64）；树莓派 5 另见 `PLATFORM=raspi5` 文档 |
| 内存 | **≥ 4 GiB** 推荐（全内存模式需容纳 ~411 MB squashfs + 系统与会话余量；过小会在 initramfs 阶段停住） |
| 固件 | UEFI；**未签名 GRUB，请关闭 Secure Boot**（否则可能 Access Denied） |
| 显卡 | 物理机常见 Intel/AMD；KVM 建议 virtio-gpu 或 QXL（镜像含 modesetting / qxl / fbdev / vesa） |
| 网络 | DHCP；站点地址由 `config.json` / 网启配置下发 |

---

## 验收结论（实验室）

在 Debian 嵌套 KVM（`qemu:///system`，4 GiB / 2 vCPU，virtio 网卡与显卡）上，对 `thinos-0.1.0-amd64-install.iso` 完成启动验证：

| 项 | 结果 |
|----|------|
| 内核 + initramfs 加载 squashfs 到 RAM | 通过（串口可见 `ThinOS: RAM root ready`） |
| 切换根文件系统 / systemd | 通过（主机名 `thin-<mac>`） |
| 图形登录界面（`thinos-gui`） | 通过（Spice 截图可见登录页与状态带） |
| 自动门禁 `make check`（文案 / IA / 基线存在等） | 构建流水线已接入 |

复现脚本：`scripts/run-thinos-kvm.sh`（直通内核 + ISO 作数据盘，规避 Secure Boot / 光驱引导差异）。

完整功能矩阵仍以 [docs/develop/acceptance.md](docs/develop/acceptance.md) 现场勾选为准（Ravada 联调、蓝牙、装机写盘等需对接真实环境）。

---

## 已知限制

1. **Secure Boot**：本版 ISO 内 GRUB EFI 未做 SB 签名；需关闭 Secure Boot，或使用已信任的启动链。
2. **全内存门槛**：可用内存不足时 initramfs 会提示并暂停；请按上表预留内存。
3. **ISO 在部分 UEFI 固件上的启动方式**：个别固件对 El Torito / 可移动介质路径敏感；可用 U 盘镜像，或在虚拟化环境用「内核 + initrd + ISO」方式验证（见上节脚本）。
4. **管理员控制台账号**：镜像内 `admin` 默认锁定；勿依赖出厂口令，请按部署文档设置。
5. **`/var/www/thinos` 发布镜像**：若站点未重新 `publish`，可能落后于本机 `dist/`；对外发布前请同步并核对 `SHA256SUMS`。

---

## 从源码构建

在 Debian（ext4，非共享文件夹）主机：

```bash
sudo make all          # gui + image + ui + media + size + check
# 或分步：
sudo make gui image ui media check
```

产物写入 `dist/`。发布到实验室 HTTP：`scripts/publish-lab.sh`（或 `make publish`）。构建细节见 [docs/build/](docs/build/)。

---

## 文档索引

| 文档 | 用途 |
|------|------|
| [docs/release/v0.1.md](docs/release/v0.1.md) | 对外介绍与截图 |
| [docs/user/media.md](docs/user/media.md) | 下载、校验、写盘 |
| [docs/user/configure.md](docs/user/configure.md) | 站点 / 配置 |
| [docs/develop/acceptance.md](docs/develop/acceptance.md) | 验收清单 |
| [docs/design/screen-map.md](docs/design/screen-map.md) | 界面映射 |

---

*ThinOS 0.1.0 — 更轻的终端，更干净的桌面。*
