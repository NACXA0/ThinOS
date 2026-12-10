# M2 — GTK3 GUI 替换 TUI

日期：2026-12-10

## 决策摘要

| 项 | 决定 |
|----|------|
| UI 技术 | GTK3 + C，单进程状态机 |
| 运行身份 | `thinos` 用户（非 root）；关机 `loginctl` + polkit；空闲 XScreenSaver |
| 二进制 | 留在 squashfs；`thinos-ui.tar` **仅数据**（manifest / CSS / strings.ui） |
| 签名 | 本轮不做；若将来 ELF 进 ui.tar，须同轮加 minisign + `min_image_version` |
| 连接超时 | 静默看门狗 60s + start 心跳 + start 绝对 10 分钟（不用总超时） |
| X/GUI 失败 | 文本 `read` 登录降级；连续崩溃 2 次粘性降级 |
| 安装提权 | GUI 验 `admin_password_hash` 后 `sudo -n thinos-install`（无 polkit agent） |
| 会话底栏 | **不做**。会话中由 remote-viewer 全屏承接，接近原生桌面；音量/网络等仅在登录侧状态带与管理面板处理 |
| 管理面板 | 登录侧亮色窗口；档位等均为面板内子页，不单独占一屏 |
| Penpot | 规格非皮肤；GTK3 Adwaita 度量；1080 全套 + 一张 1280×1024 登录 |

## 为何 ui.tar 只需 sha256

载荷是文案与 CSS，不是可执行代码。篡改最多改显示，不能直接 RCE。ELF 若进入网络包，sha256 不够。

## 安全相关已知点

- Logo 连点 5 次只是露出管理员入口，**不是**安全边界；口令是 `admin_password_hash`。
- 文本降级路径 **无空闲锁**（共用终端弱点，已接受）。
- `auto.login` 空闲仅为遮挡（任意键揭开），因无可比对密码。
- viewer 经 `PR_SET_PDEATHSIG`；登录服务 `KillMode=control-group`。
- 凭据只经 fd，见 [gui-protocol.md](../protocol/gui-protocol.md)。

## 内存底线

| 路径 | 门槛 | 状态 |
|------|------|------|
| GUI | 2048MB | 已定 |
| 文本 | 1024MB | **暂定**，待 lab 测 remote-viewer RSS 后改为约 2×RSS |

## 音量

`wpctl` 依赖用户会话总线：`dbus-run-session` + pipewire + wireplumber。无总线时音量钮不可用，其余照常。

## 双开 SPICE

同一用户两终端并发同一 VDI：本轮不改协议。lab 实测结果：□ 未测（补测后勾选并记现象）。

## 体积

构建后填入 `make size` 实绩；红线仍 550MB，越线再附差异报告上调。
