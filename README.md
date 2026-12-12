# ThinOS

**开机，即桌面。**

ThinOS 是专为云桌面准备的瘦客户机系统：没有沉重的本机桌面，只有干净的中文登录界面，以及一键进入的远程办公环境。插上网线，开机，登录——教室、营业厅、办公大厅，都可以同样简单。

---

<p align="center">
  <img src="assets/screenshots/login.png" alt="ThinOS 登录界面" width="780" />
</p>
<p align="center"><sub>开机即达的中文登录界面</sub></p>

## 核心能力

| | |
|:---|:---|
| **一键进桌面** | 输入账号即可连接 Ravada 云桌面，多台机器时点选磁贴 |
| **开箱三种启动** | 网启 · 安装 ISO · U 盘镜像，按现场条件选用 |
| **全内存运行** | 系统在内存中运行，公共终端更干净、更好管 |
| **中文管理面板** | 网络、外设、声音、画面、电源与装机，登录屏即可配置 |
| **场景一键切换** | 省流 / 办公 / 设计 / 影音，普通用户不必理解底层参数 |

<p align="center">
  <img src="assets/screenshots/connecting.png" alt="连接中" width="780" />
</p>
<p align="center"><sub>登录之后进入远程桌面会话</sub></p>

## 三步开始使用

1. **下载** 本版安装盘：`thinos-0.1.0-amd64-install.iso`（或 U 盘镜像）  
2. **写入** U 盘并启动（可选先做 MD5 校验）  
3. **登录** 云桌面账号，开始办公  

完整下载、校验、RustFS 与 Debian/Ubuntu 写盘命令 → **[使用手册](docs/user/media.md)**  
本版介绍 → **[ThinOS 0.1 发布说明](docs/release/v0.1.md)** · 交付物与校验 → **[RELEASE.md](RELEASE.md)**

<p align="center">
  <img src="assets/screenshots/vm_select.png" alt="多桌面选择" width="780" />
</p>
<p align="center"><sub>多桌面时，选一台即可进入</sub></p>

## 日常就这些事

- **连桌面** — 登录界面输入账号密码  
- **换一台电脑用** — 同一账号，换终端登录即可  
- **装到本机硬盘 / 做专用 U 盘** — 登录屏打开管理面板  
- **改公司 VDI 地址** — 由管理员下发配置，终端自动跟随  

<p align="center">
  <img src="assets/screenshots/admin-connect.png" alt="管理面板" width="780" />
</p>
<p align="center"><sub>装机与外设，都在中文管理面板里</sub></p>

<p align="center">
  <img src="assets/screenshots/lock.png" alt="锁屏" width="380" />
  &nbsp;
  <img src="assets/screenshots/power-menu.png" alt="电源菜单" width="380" />
</p>
<p align="center"><sub>锁屏 · 电源菜单</sub></p>

<p align="center">
  <img src="assets/screenshots/admin-bluetooth.png" alt="蓝牙" width="380" />
  &nbsp;
  <img src="assets/screenshots/admin-usb.png" alt="USB" width="380" />
</p>
<p align="center"><sub>管理面板 · 蓝牙与 USB</sub></p>

## 文档导航

| 我想… | 打开 |
|-------|------|
| 下载、校验、写 U 盘 | [docs/user/media.md](docs/user/media.md) |
| 快速上手 | [docs/user/quickstart.md](docs/user/quickstart.md) |
| 本版发布说明 | [docs/release/v0.1.md](docs/release/v0.1.md) |
| 改站点配置 | [docs/user/configure.md](docs/user/configure.md) |
| 全部用户文档 | [docs/user/](docs/user/) |

自构建、二次开发、实验室搭建等进阶内容，请从 [docs/README.md](docs/README.md) 进入文档体系（日常使用不必阅读）。  
ARM / 树莓派 5 出盘：[docs/build/05-arm-raspi.md](docs/build/05-arm-raspi.md)。

---

许可见 [LICENSE](LICENSE)。  
产品截图清单见 [assets/screenshots/README.md](assets/screenshots/README.md)。
