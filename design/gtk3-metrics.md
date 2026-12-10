# Debian 13 GTK3 Adwaita 度量（实现目标）

从 `libgtk-3-0` Adwaita `gtk.css` 归纳的默认值；ThinOS 热区另列。

| 令牌 | GTK3 默认（约） | ThinOS 热区 |
|------|-----------------|-------------|
| 窗口背景 | `#f6f5f4` | 同左 |
| 前景文字 | `#2e3436` | 同左 |
| 选中/强调 | `#3584e4` | 同左 |
| 边框 | `#cdc7c2` | 同左 |
| 错误红 | `#c01c28` | 同左 |
| 按钮高度 | ~34px | **min 44px** |
| 输入框高度 | ~34px | **min 44px** |
| 按钮圆角 | ~5px | 同左（非 libadwaita 胶囊） |
| 默认字体 | Cantarell / 文泉驿微米黑 | 同左 |

**不是实现目标：** libadwaita 大圆角、底部工具栏强调色条、GTK4 间距体系。

测量命令（构建根内）：

```bash
python3 - <<'PY'
import gi
gi.require_version('Gtk','3.0')
from gi.repository import Gtk
b=Gtk.Button(label='测'); b.show()
print(b.get_preferred_height())
PY
```
