# Penpot → ThinOS 验收清单

对照物：**仅** git 内 `assets/design-baseline/` + [tokens.md](../../design/tokens.md) + [screen-map.md](screen-map.md) + [ui-semantics.md](ui-semantics.md)。  
目标：1080p 下**结构与布局同构**基线；GTK 引擎级差异可备案。不连现场 Penpot。

记录：日期 ________  测试人 ________  镜像 ________  基线 commit ________

## A. 离线门禁

| 项 | 命令 / 检查 | 结果 |
|----|-------------|------|
| 基线文件齐全 | `tests/check-baseline-present.sh` | |
| 文案禁词 | `tests/check-ui-copy.sh` | |
| 侧栏 IA == labels（蓝牙→USB） | `tests/check-admin-ia.sh` | |

## B. 结构 + 视觉令牌（walk 1080p）

| 项 | 期望 | 结果 |
|----|------|------|
| 会话深色渐变背景 | tokens session.bg.* | |
| 登录白卡 + 卡外词标 | `login.png` | |
| 状态带 7 图标芯片 | 非纯文字串 | |
| QS 开：indigo 磁贴 + 三环 | `qs/quick-settings-on.png` | |
| 锁屏：时钟+日期+一行解锁 | `lock.png` | |
| 选机：三信息卡 | `select-vm.png` | |
| 管理浮层 + 分组侧栏 + × | `admin.png` | |
| 侧栏无「安全」、无 footer | | |
| 无旧会话底栏 | | |

## C. 核心交互

| 项 | 基线 | 结果 |
|----|------|------|
| 电源菜单→关机确认（仅本机+红倒计时） | power-menu / dialog-power-shutdown | |
| 登录失败蓝横幅+知道了 | login-fail | |
| 错误默认折叠日志 | error | |
| 连接测试条 | admin-connect | |
| USB 本机/重定向/禁止 | admin-usb | |
| 蓝牙绿标 + 移除确认 | admin-bluetooth | |

## D. 子页字段齐

| 页 | 齐 |
|----|----|
| 声音（设备+双滑条+VU） | |
| 画面（四场景+缩放亮度） | |
| 语言与输入（时区 NTP 等） | |
| 电源（空闲/合盖/VDI） | |
| 性能（四卡+条图） | |
| 关于（版本/镜像/渠道/硬件） | |

## E. 布局叠图（L1）

| 项 | 结果 |
|----|------|
| `tests/check-ui-layout.sh`（或目视半透明叠图）1080p ±4px | |
| 窄屏抽测 1280×800 / 1366×768 不裁切 | |

## F. 预览环（界面期）

```bash
sudo make gui
bash tests/walk-states.sh
# 查看 out/walk-states/*.png — 勿先 make image
```

## G. 完整构建（仅界面签字后）

```bash
sudo make gui && sudo make image && sudo make ui && sudo make media
sudo make check && sudo make check-size
```

## H. Design / Build 互斥

见 [lab-setup.md](../develop/lab-setup.md#designbuild-互斥)。
