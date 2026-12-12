# GUI 高保真（Penpot → GTK3）

本轮 **按 `assets/design-baseline/` 做布局与视觉对齐**（见 [tokens.md](../../design/tokens.md)、[penpot-acceptance.md](../design/penpot-acceptance.md)）。

- 结构 / 文案 / 交互 / 关键视觉（背景、状态带、QS 三环、锁屏形态、选机卡片、管理浮层）必须同构基线。
- 允许 GTK3 引擎级差异（抗锯齿、焦点环、图标主题）；备案于 acceptance。
- 响应式：以 **1920×1080** 为典型验收；其它分辨率可读且不裁切。
- 界面迭代：`make gui` + `tests/walk-states.sh` 截图；**签字前不做完整 `make image`。**

Penpot 文件仍是规格源；改稿后必须重导基线再 Build。
