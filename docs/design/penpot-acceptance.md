# Penpot → ThinOS 验收清单

对照物：**仅** git 内 `assets/design-baseline/` + 本文 + [screen-map.md](screen-map.md)。  
不要求 GTK4 / 像素级；要求结构、文案、交互与基线一致（[gtk3-metrics.md](../../design/gtk3-metrics.md)）。

记录：日期 ________  测试人 ________  镜像 ________  基线 commit ________

## A. 离线门禁（Windows / WSL，无需 VM）

| 项 | 命令 / 检查 | 结果 |
|----|-------------|------|
| 基线文件齐全 | `tests/check-baseline-present.sh` | |
| 文案禁词 | `tests/check-ui-copy.sh` | |
| 侧栏 IA == screen-map | `tests/check-admin-ia.sh` | |

## B. 结构对齐（Build / walk-states）

| 项 | 期望 | 结果 |
|----|------|------|
| 管理面板为侧栏 + Stack，非 Notebook 六页 | 十页标签见 screen-map | |
| 无会话底栏覆盖 | 会话中无旧底栏 | |
| 登录侧有状态带 | 与 `login.png` 同区 | |
| 登录侧可开 QS | 与 `qs/quick-settings-*.png` 同构 | |
| 侧栏无「安全」、无 footer | | |

## C. 核心交互（Lab 勾选）

| 项 | 基线参考 | 结果 |
|----|----------|------|
| 侧栏单击切换子页 | admin-* | |
| 连接：测试条/状态 | admin-connect | |
| 网络页可达 | admin-network | |
| USB：单行设备 + 策略文案右对齐 | admin-usb | |
| 蓝牙：绿色图标、无圆点；移除确认 | admin-bluetooth + dialog-bt-remove | |
| 关机：关机(59s) + 取消 + power 图标 | dialog-power-shutdown | |
| 错误：大日志 + 底栏收起/重试 | dialog-error-log / error | |

## D. 其余子页

| 页 | 基线 | 齐 / stub | 结果 |
|----|------|-----------|------|
| 声音（含麦测 VU） | admin-sound | | |
| 画面（下拉 + 档位） | admin-display | | |
| 语言与输入 | admin-language | | |
| 电源策略 | admin-power | | |
| 性能 | admin-performance | | |
| 关于 | admin-about | | |

后端未齐时允许 **stub + 本表标注**，不挡镜像门禁策略时须在备注写明。

## E. Build 镜像门禁

在 **VMware Debian 本地 ext4** 工作副本：

```bash
sudo make gui && sudo make image && sudo make ui && sudo make media
sudo make check && sudo make check-size
```

| 项 | 结果 |
|----|------|
| make gui | |
| make image / ui / media | |
| make check（含 walk-states / compare-baseline 若已接入） | |
| make check-size | |
| dist/ 产物 | |

## F. Design / Build 环境

见 [lab-setup.md — Design/Build 互斥](../develop/lab-setup.md#designbuild-互斥)。  
改 Penpot 规格后必须重导基线并提交，再切回 Build。
