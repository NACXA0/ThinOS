# 产品截图

由实验室 `tests/walk-states.sh`（Xvfb **1920×1080**）实拍，对照 `assets/design-baseline/`。

界面迭代：`sudo make gui` → `bash tests/walk-states.sh` → 将 `out/walk-states/*.png` 同步到本目录。

固定壳 vs 数据驱动说明见 [`docs/design/ui-semantics.md`](../../docs/design/ui-semantics.md)。  
展开态：`qs-panel.png`、`power-popover.png`。

文件名与 walk-states **同名**，不再使用 `01-`/`02-` 编号别名。

## 主图（文档 / README）

| 文件 | 画面 |
|------|------|
| `login.png` | 登录（深色壳 + 白卡） |
| `vm_select.png` | 选择桌面 |
| `admin-connect.png` | 管理面板 · 连接 |
| `connecting.png` | 连接中（进入远程桌面前） |

VDI 全屏会话画面依赖真实 Ravada 会话，仓库不放占位 SVG。

## 画廊

`splash` `login` `connecting` `vm_select` `error` `lock` `power-menu`  
`admin` / `admin-*`（侧栏：连接→网络→蓝牙→USB→声音→画面→语言与输入→电源→性能→关于）  
`qs-panel` `power-popover`

令牌与验收：`design/tokens.md`、`docs/design/penpot-acceptance.md`。
