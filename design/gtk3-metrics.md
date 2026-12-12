# Debian 13 GTK3 Adwaita 度量（实现目标）

视觉令牌（色、圆角、阴影、1080p 几何、响应式规则）见 **[tokens.md](tokens.md)**（真源：`assets/design-baseline/`）。

从 `libgtk-3-0` Adwaita `gtk.css` 归纳的控件默认；ThinOS 热区另列。

| 令牌 | GTK3 默认（约） | ThinOS |
|------|-----------------|--------|
| 管理窗背景 | `#f6f5f4` | 同左（会话壳用 tokens 深色渐变） |
| 前景文字 | `#2e3436` | 管理正文；会话用白/浅灰 |
| 选中/强调 | `#3584e4` | 登录钮 / 侧栏选中 |
| 边框 | `#cdc7c2` | 同左 |
| 破坏红 | — | `#e53935`（跟 Penpot 电源主色） |
| 按钮高度 | ~34px | **min 44px** |
| 输入框高度 | ~34px | **min 44px** |
| 按钮圆角 | ~5px | **~10px**（非 libadwaita 胶囊） |
| 默认字体 | Cantarell / 文泉驿微米黑 | 同左 |

**不是实现目标：** libadwaita 大圆角胶囊、底部工具栏强调色条、GTK4 间距体系。

本轮目标：结构与布局同构 Penpot 基线；GTK 引擎级差异可验收备案。
