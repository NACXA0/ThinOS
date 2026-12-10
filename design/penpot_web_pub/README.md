# ThinOS 宣传站 Penpot

对应静态站 [`web-pub/`](../../web-pub/) 的桌面线框（1440×900）与品牌色板。

| 文件 | 说明 |
|------|------|
| `thinos-web-pub.penpot` | 导入 Penpot 的 v3 ZIP |
| `build_penpot.py` | 生成脚本 |

## 页面

- `00-tokens` — 色板
- `01-home` … `07-about` — 与站点栏目一致（首页 / 产品 / 解决方案 / 使用教程 / 下载 / 定价 / 关于）

## 重新生成

```bash
# 推荐（本机无 Python 时也可用）
node design/penpot_web_pub/build_penpot.mjs

# 或
python3 design/penpot_web_pub/build_penpot.py
```

GUI 登录界面设计见 [`../penpot_thinos/`](../penpot_thinos/)。
