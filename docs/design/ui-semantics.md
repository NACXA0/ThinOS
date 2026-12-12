# UI 元素语义：固定壳 vs 数据驱动

对照实现与 `assets/design-baseline/`。验收时区分两类元素，避免把演示数据当成「写死界面」。

## 会话壳（固定）

| 元素 | 含义 |
|------|------|
| 深色渐变背景 | 会话全屏壳 |
| 右上状态带位置 | 固定锚点；**芯片数值**每 2s 刷新本机采样 |
| 右上 QS 卡片 | 点击状态带展开；磁贴打开对应管理页（口令门禁） |
| 右下红色「电源」pill | 固定入口 → **本机**电源菜单（锁定/注销/重启/关机） |
| 闪屏 TO + 进度条 | 启动过渡 |
| 登录卡结构 | 固定表单；空用户名/空密码有即时提示 |
| 错误卡结构 | 图标+标题+一行说明固定；文案见 [error-catalog.md](error-catalog.md) |
| 锁屏时钟/日期 | 时间实时；密码空/错有提示 |
| 选机窗 `#vm-window` | 窗壳固定；卡片随机器列表 |
| 管理浮层壳 | 侧栏 IA 固定；表单带格式限制 |

## 数据驱动（管理页：打开有真数据 · 操作有副作用）

| 元素 | 数据 / 行为 |
|------|-------------|
| 状态带音量/蓝牙/网络/电量/CPU/内存 | `/proc`、pactl、bluetoothctl、路由表；RTT=`ping`；吞吐=`/proc/net/dev` 差分 Mbps |
| QS 三环 + 磁贴数值 | 同上；点击 → 管理「网络/蓝牙/声音/画面/性能」 |
| 屏幕键盘开关 | `thin_osk_set_active` → `onboard`/`florence` |
| 选机卡片 | Ravada 列表；卡上「电源」= **该 VDI 主机** |
| 连接 · 测试连接 | 校验 URL 后探测；**成功则写入** `ravada_url` overlay |
| 连接 · 本机标识 | `thinos-set-hostname` **应用**主机名 |
| 网络页 | `thinos-net` 读状态；DHCP/静态/有线/Wi‑Fi **应用**到 networkd/iwd |
| USB 列表 | `lsusb`；默认策略写入 `usb_default_policy`；白名单仍写 `usb_allow` |
| 蓝牙页 | `thinos-bt-pair --list`；开关/连接/断开/移除/扫描 **应用** |
| 声音页 | `thinos-audio` 列表/默认设备/音量 **应用** |
| 画面 · 场景 | 省流/办公/设计/影音 → profile overlay + `active-profile` |
| 画面 · 分辨率/缩放/亮度 | `thinos-display` **应用** |
| 语言 · 时区/NTP | overlay + `thinos-time` **应用** |
| 语言 · 语言/键盘/指针/触控板 | `thinos-locale` **应用** |
| 电源 · 空闲锁屏 | `idle_minutes` overlay（session 消费） |
| 电源 · 空闲挂起 | `idle_suspend_minutes`；非「从不」时 unmask suspend |
| 电源 · 合盖锁定 | `lid_lock` + logind drop-in **应用** |
| 电源 · 允许关机/重启 | overlay + 电源菜单可见性 |
| 性能页 | 本机采样；Mbps/RTT **非占位** |
| 关于 · 版本 | `/etc/thinos/version` |
| 安装目标盘 | 盘名字符限制 + GB 正整数确认 |

## 空态 / walk

- 无机器：选机窗提示「暂无可用桌面」。
- walk-states：只演示 UI，不改真实本机网络/关机；助手支持 `--dry-run` 供测试。

## 字号

见 `design/tokens.md` / `ui/gui/data/gtk.css`。
