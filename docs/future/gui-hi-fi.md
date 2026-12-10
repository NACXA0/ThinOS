# GUI 高保真原型（Penpot）

功能 GUI（GTK3）本轮只保证可交互，**不追求与原型像素一致**。Penpot 文件是规格与验收参照。

## 交付物

- [design/penpot_thinos/thinos-gui.penpot](../../design/penpot_thinos/thinos-gui.penpot) — 可导入 Penpot 的 v3 ZIP
- [design/penpot_thinos/build_penpot.py](../../design/penpot_thinos/build_penpot.py) — 生成脚本
- [design/gtk3-metrics.md](../../design/gtk3-metrics.md) — Debian 13 GTK3 Adwaita 度量

## 组件库说明

Penpot Hub 的 [GNOME Components](https://penpot.app/penpothub/libraries-templates/gnome-components) 与 ALT Adwaita Design Kit 是 **GTK4/libadwaita** 风格。可参考布局语言，**控件尺寸与配色不能直接当实现目标**。本项目组件按 GTK3 Adwaita + ThinOS 44px 热区绘制。

## 页面范围

- 组件页
- 1920×1080 全套屏幕（含启动闪屏状态位、锁屏、电源菜单、错误日志展开、亮色管理面板各子页；**不含**会话底栏——会话中接近原生桌面）
- 一张 1280×1024 登录（5:4 密度核对）
- 流程页

生成：

```bash
python3 design/penpot_thinos/build_penpot.py
```
