# 自己构建 ThinOS

面向需要改包、改界面或二次出包的管理员 / 开发者。

## 路径一览

```
① 准备环境与上游包     01-prepare.md
② 按站点自定义           02-customize.md
③ 执行构建               03-build.md     → 产物进入 ../../dist/
④ 发布到网启 / 下载区   04-publish.md
⑤ ARM / 树莓派 5         05-arm-raspi.md
```

| 步骤 | 文档 |
|------|------|
| 下载 Debian 之后做什么 | [01-prepare.md](01-prepare.md) |
| 如何自定义 | [02-customize.md](02-customize.md) |
| 如何构建（amd64） | [03-build.md](03-build.md) |
| 如何发布 | [04-publish.md](04-publish.md) |
| **ARM / Raspi 5 自构建与出盘** | [05-arm-raspi.md](05-arm-raspi.md) |

### 一句话对照

- **Debian 13 amd64 构建机** → `sudo make all`（已验证）  
- **Raspi 5 + RaspiOS/Debian arm64** → `sudo make all PLATFORM=raspi5`（链条已接通，待真机验收）

只想用现成包 → [../user/download.md](../user/download.md)。
