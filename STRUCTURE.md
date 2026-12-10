# 仓库结构（用户视角）

打开仓库时，先认这三个目录：

| 目录 | 一句话 |
|------|--------|
| **[`dist/`](dist/)** | **ThinOS 成品**在这里（ISO / U 盘镜像 / squashfs / MD5SUMS） |
| **[`upstream/`](upstream/)** | **别人的** ISO / deb（Debian、Ravada），用来搭环境，不是 ThinOS |
| **[`docs/user/`](docs/user/)** | 下载、部署、改配置的说明书 |

```text
ThinOS/
│
├── dist/                 ★ 最终系统包（ISO / USB / squashfs）
├── upstream/             ★ 上游原材料（Debian ISO 等）
├── docs/
│   ├── release/          面向用户的版本发布说明
│   ├── user/             下载、写盘、配置
│   ├── build/            自构建四步：准备→自定义→构建→发布
│   ├── design/           产品架构与能力
│   ├── develop/          实验室 / 验收 / 安全约定
│   ├── protocol/         GUI 协议
│   ├── decisions/        技术决策记录
│   └── future/           未排期能力
│
├── netboot/              网启样例（iPXE / nginx / config 模板）
├── assets/screenshots/   产品截图
│
├── build/                （开发）组装镜像的 hooks 与包列表
├── rootfs-overlay/       （开发）写入镜像的配置与服务
├── ui/                   （开发）登录 GUI 与连接脚本
├── design/               （设计）Penpot：penpot_thinos（GUI）/ penpot_web_pub（宣传站）
├── web-pub/              （宣传）静态官网；opendesk/ 为参考存档
├── tests/                （开发）自动检查
├── scripts/              （实验室）同步 / 引导 / 发布
└── tools/                （实验室）Windows SSH 辅助
```

## 两条常见路径

**A. 我是运维，只要能装上**

`docs/user/download.md` → 拿到 `dist/` 内容 → `docs/user/quickstart.md`

**B. 我下载了 Debian，想自己出 ThinOS**

`upstream/` 放好上游包 → `docs/build/01-prepare.md` → `02-customize` → `03-build` → 打开 `dist/`

**C. 树莓派 5**

见 `docs/build/05-arm-raspi.md`：`sudo make all PLATFORM=raspi5`
