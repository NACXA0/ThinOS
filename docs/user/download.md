# 下载 ThinOS

## 你要下载哪些文件？

成品都在发布包 / 仓库 [`dist/`](../../dist/) 说明的那一类文件里：

| 文件 | 做什么用 |
|------|----------|
| **`thinos-*-amd64-install.iso`** | 安装 / 体验用启动盘（光驱或 U 盘） |
| **`thinos-*-amd64-usb.img`** | 直接写入 U 盘的整盘镜像 |
| `thinos-*-amd64.squashfs` | 网启或高级部署用的系统本体 |
| `thinos-ui.tar` + `.sha256` | 界面文案包（可单独更新） |
| **`MD5SUMS`** | 可选校验（推荐） |
| `SHA256SUMS` | 更强校验 |
| `config.json`（或 example） | 连哪台 VDI、联系方式等 |

大多数人**只需要 ISO 或 USB 镜像 + MD5SUMS**，按 [media.md](media.md) 写成启动盘即可。

## 去哪里下？

1. 本版本说明：[../release/v0.1.md](../release/v0.1.md)  
2. 管理员提供的下载页 / RustFS 桶（步骤见 [media.md](media.md)）  
3. 自构建完成后打开本机 [`dist/`](../../dist/)

请勿把 `upstream/` 里的 Debian 原版 ISO 当成 ThinOS。

## 可选：MD5 校验

```bash
# Debian / Ubuntu
md5sum -c MD5SUMS
```

通过后再写入 U 盘。完整示例（含 RustFS、`dd`）见 [media.md](media.md)。

下一步：[quickstart.md](quickstart.md)。
