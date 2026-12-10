# `upstream/` — 上游原材料（不是 ThinOS）

这里放 **Debian / Ravada 等别人的安装包**，用来搭实验室或当构建参考。  
**不要把本目录里的 ISO 当成 ThinOS 去发给终端用户。**

ThinOS 成品在 [`../dist/`](../dist/)。

## 需要准备的文件

| 文件 | 用途 | 获取 |
|------|------|------|
| `debian-13.8.0-amd64-netinst.iso` | 安装实验室 Debian VM | [Debian 官方](https://www.debian.org/distrib/) trixie/13 amd64 netinst |
| `debian-13-nocloud-amd64.qcow2` | 实验室里跑测试桌面 VM | [Debian cloud images](https://cloud.debian.org/images/cloud/) |
| `ravada_2.4.6_debian-13_all.deb` | 实验室安装 Ravada VDI | Ravada 发行页 / 内部镜像源 |

下载后放到**本目录**（文件名可按实际版本调整，并同步改 `scripts/lab.env` 里的路径）。

## 下载完 Debian 原镜像之后做什么？

完整步骤见自构建指南：

1. [准备环境与上游包](../docs/build/01-prepare.md)  
2. [如何自定义](../docs/build/02-customize.md)  
3. [如何构建](../docs/build/03-build.md)  
4. [发布到网启](../docs/build/04-publish.md)  

若你只是运维、不构建：忽略本目录，直接去 [`dist/`](../dist/) 与 [用户文档](../docs/user/README.md)。
