# ThinOS 静态宣传站（面向用户）

对照 OpenDesk 官网的栏目与商业表述：产品宣传、解决方案、使用教程、下载、定价（本体开源 + 支持付费）、商务合作。

参考存档：[`opendesk/`](opendesk/)（仅作表述与栏目参考，非本站内容）。

设计线框：[`design/penpot_web_pub/`](../design/penpot_web_pub/)。

## 页面

| 文件 | 说明 |
|------|------|
| `index.html` | 首页 |
| `product.html` | 产品 |
| `solution.html` | 解决方案 |
| `guide.html` | 使用教程 |
| `download.html` | 下载 |
| `pricing.html` | 定价与商务合作 |
| `about.html` | 关于 |

## 上线前请替换

- `pricing.html` / `about.html` 中的商务邮箱、微信 / 电话
- 定价数字可按实际策略调整
- 下载入口接到真实 Releases 或网盘

## 本地预览

```bash
cd web-pub
npx --yes serve -l 8765 .
```

打开 <http://127.0.0.1:8765/>。
