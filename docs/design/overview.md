# 产品架构概览

## 一句话定位

基于 Debian 13 的全内存瘦终端：无完整桌面环境（Xorg + 极简 WM），原生 SPICE 接入 Ravada VDI；会话中不叠加 ThinOS 会话底栏或其它宿主 UI，目标是让远程桌面接近原生桌面体验。支持 iPXE 网启、磁盘安装与 U 盘安装，配置由 `config.json` 集中下发。设置与装机集中在登录侧的中文**管理面板**（亮色，内含连接 / 网络诊断 / 档位 / USB / 电源 / 关于等子页），不另开独立「档位」屏幕。

## 运行时拓扑

```
iPXE → HTTP 拉取 squashfs → RAM（tmpfs overlay，镜像只读）
tty1: thinos-login → Xorg + openbox + thinos-gui（GTK3 状态机）
  ├─ 普通用户 → ravada-connect（fd3 协议）→ .vv → remote-viewer 全屏
  ├─ Logo×5 + admin_password_hash → 管理面板
  ├─ X/GUI 失败 → 文本登录降级
  └─ 可选持久化: /var/cache/thinos（小 ext4，可 LUKS+TPM）
外设: usbredir + PipeWire + CUPS + WebDAV + vdagent
网络: networkd 有线 + iwd WiFi + USB 共享，链路探测 → 场景档位
```

## 能力结论摘要

| 需求 | 结论 |
|------|------|
| Debian 13 + 中文 + 全内存网启 | 可行 |
| 原生 SPICE（无完整 DE） | 可行 |
| USB / 音频 / 打印 / 多屏 / 剪贴板 | 现成组件 |
| 本地文件 → VDI | WebDAV 文件级共享（块级映射已放弃） |
| 摄像头 | 仅 usbredir 整设备转发 |
| 多网络 + 场景档位 | 支持 |
| TPM | 机器身份认证，可裁剪 |
| 扫码登录 | 需自建 sidecar，P2 可推迟 |
| HDR / 跨通道动态 QoS | 不可行，已放弃 |

## 可安装形态

1. 安装到本机磁盘后可直接启动（无需 PXE）
2. 安装到 U 盘：可作为授权设备自动登录；安装时可预留私有存储分区

## 界面发布

界面文案经 `thinos-ui.tar`（仅 `.ui` / CSS / manifest）独立发布；改 C 代码需重发镜像。详见 [M2 决策](../decisions/M2-gtk3-gui.md) 与 [GUI 协议](../protocol/gui-protocol.md)。

## 优先级路线

- **P0**：构建管线、网启、ravada-connect、USB/音频、中文 GUI、admin、WebDAV、Xorg 基线
- **P1**：WiFi、管理面板完整化、多屏、打印、媒体档 UI、持久化、摄像头白名单
- **P2**：TPM、扫码登录、多 VDI 映射、硬件密钥
- **远期**：云中继、多会话体验  
- **ARM / Raspi 5**：构建链条已接通（`PLATFORM=raspi5`），真机验收见 [../build/05-arm-raspi.md](../build/05-arm-raspi.md)

## 已放弃

HDR、跨通道动态 QoS、块级磁盘映射到远程 VDI、NFS 根网启（改用 HTTP squashfs 进 RAM）。
