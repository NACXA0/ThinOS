# Screen map — Penpot → GTK3

真源：Penpot **GNOME-Components**；验收对照 `assets/design-baseline/`。
实现栈：`ui/gui/` GTK3 + C（[M2](../decisions/M2-gtk3-gui.md)）。
一致标准：结构 / 文案 / 交互（[gtk3-metrics.md](../../design/gtk3-metrics.md)），非 GTK4 像素级。

## 全屏状态

| Penpot 页 | 基线 PNG | 主要代码 | walk 状态 |
|-----------|----------|----------|-----------|
| 屏 · 启动闪屏 | `1080/splash.png` | `screens.c` splash | `splash` |
| 屏 · 登录 | `1080/login.png` | `screens.c` login + 状态带 | `login` |
| 屏 · 登录失败 | `1080/login-fail.png` | login + 错误横幅 | `login-fail` |
| 屏 · 错误 | `1080/error.png` + `dialog-error-log.png` | `screens.c` / error UI | `error` |
| 屏 · 锁屏 | `1080/lock.png` | lock screen | `lock` |
| 屏 · 电源菜单 | `1080/power-menu.png` + `dialog-power-shutdown.png` | power dialog | `power` |
| 屏 · 选择虚拟机 | `1080/select-vm.png` | select VM | `select-vm` |
| 屏 · 流程 | `1080/flow.png` | （文档/示意） | — |
| 屏 · 管理面板 | `1080/admin*.png` | `admin.c` + Stack | `admin-*` |

## 管理面板侧栏 IA（无「安全」、无侧栏底栏）

| 侧栏标签 | 基线 | 实现入口 |
|----------|------|----------|
| 连接 | `admin-connect.png` | Stack page |
| 网络 | `admin-network.png` | Stack page |
| 蓝牙 | `admin-bluetooth.png` | Stack page |
| USB | `admin-usb.png` | Stack page |
| 声音 | `admin-sound.png` | Stack page |
| 画面 | `admin-display.png` | Stack page |
| 语言与输入 | `admin-language.png` | Stack page |
| 电源 | `admin-power.png` | Stack page |
| 性能 | `admin-performance.png` | Stack page |
| 关于 | `admin-about.png` | Stack page |

**禁止**出现在侧栏：`安全`。  
**禁止**会话覆盖底栏（旧 session bar）；设置入口在登录侧 **状态带 + 快捷设置（QS）**。

## 登录侧状态带 / QS

| 组件 | 基线 | 说明 |
|------|------|------|
| 状态带 | 见各 `1080/*.png` 右上 | 登录 / 锁屏 / 错误等 |
| 快捷设置 | `qs/quick-settings-on.png` / `off.png` | 登录侧展开面板 |

## 对话框

| 交互 | 基线 | 要点 |
|------|------|------|
| 关机确认 | `dialog-power-shutdown.png` | 主按钮「关机(59s)」+「取消」+ power 图标 |
| 蓝牙移除 | `dialog-bt-remove.png` | 确认后移除 |
| 错误日志 | `dialog-error-log.png` | 大日志区；底部收起/重试 |
| 主机关机/重启 | `dialog-host-shutdown.png` / `reboot.png` | 选机流程 |

## 文案禁词（离线门禁）

实现与 `strings.ui` / 源码用户可见字符串不得包含：

- `安全`（作为管理导航项）
- 旧会话底栏相关用户可见标签（若仍残留须删除）

完整勾选清单见 [penpot-acceptance.md](penpot-acceptance.md)。固定壳与数据驱动元素见 [ui-semantics.md](ui-semantics.md)。
