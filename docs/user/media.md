# 安装 ISO 与 U 盘镜像

ThinOS 提供两种可启动介质，方便没有网启环境时也能用：

| 文件 | 用途 |
|------|------|
| `thinos-0.1.0-amd64-install.iso` | 光驱 / 虚拟机光驱 / 可直接 `dd` 到 U 盘 |
| `thinos-0.1.0-amd64-usb.img` | 预置的 U 盘整盘镜像，写入后即插即用 |

二者启动后进入与网启相同的中文登录界面；需要长期使用时，再在管理面板里「安装到本机磁盘」。

下载入口与校验文件说明见 [download.md](download.md)。发布说明见 [../release/v0.1.md](../release/v0.1.md)。

---

## 可选：校验 MD5（推荐）

发布包旁会附带 `MD5SUMS`（以及 `SHA256SUMS`）。校验通过再写入 U 盘，避免下坏了白刷。

### Ubuntu / Debian

```bash
cd ~/Downloads/thinos-v0.1   # 你的下载目录
md5sum -c MD5SUMS
# 或更稳妥：
sha256sum -c SHA256SUMS
```

全部显示 `OK` 即可。若提示 `FAILED`，请重新下载该文件。

只想核对某一个文件：

```bash
md5sum thinos-0.1.0-amd64-install.iso
# 与 MD5SUMS 中对应行比对
```

### Windows（PowerShell）

```powershell
Get-FileHash .\thinos-0.1.0-amd64-install.iso -Algorithm MD5
Get-Content .\MD5SUMS
```

把算出的哈希与 `MD5SUMS` 里同名文件一行对照。

---

## 从 RustFS 下载（对象存储）

若管理员把成品放在 **RustFS**（S3 兼容）上，可用官方客户端 `rc`。

### 安装 `rc`（Debian / Ubuntu）

```bash
# 以发布页版本为准，下例仅示意
curl -fLO https://github.com/rustfs/cli/releases/download/v0.1.30/rustfs-cli-linux-amd64-v0.1.30.tar.gz
tar -xzf rustfs-cli-linux-amd64-v0.1.30.tar.gz
sudo install -m 0755 rc /usr/local/bin/rc
rc --version
```

### 配置站点并下载

向管理员索取：访问地址、Access Key、Secret Key、桶名。

```bash
# 别名可自定，例如 thinos
rc alias set thinos https://rustfs.example.com ACCESS_KEY SECRET_KEY

# 列出发布目录
rc object list thinos/thinos-releases/v0.1/

# 下载整包到当前目录
mkdir -p ~/Downloads/thinos-v0.1 && cd ~/Downloads/thinos-v0.1
rc object copy --recursive thinos/thinos-releases/v0.1/ ./

# 校验
md5sum -c MD5SUMS
```

也可用控制台：登录 RustFS Console → 进入桶 → 选择文件 → 下载，再在本机执行 `md5sum -c MD5SUMS`。

兼容写法（旧命令）：`rc cp --recursive thinos/thinos-releases/v0.1/ ./`

---

## 写入 U 盘（Debian / Ubuntu）

**会清空目标 U 盘，请确认设备名。**

```bash
# 插入 U 盘后查看设备名（例如 /dev/sdb，不要写成 sdb1）
lsblk -o NAME,SIZE,MODEL,TRAN

# 方式 A：写 ISO（hybrid，一般可启动）
sudo dd if=thinos-0.1.0-amd64-install.iso of=/dev/sdX bs=4M status=progress oflag=sync

# 方式 B：写专用 USB 镜像
sudo dd if=thinos-0.1.0-amd64-usb.img of=/dev/sdX bs=4M status=progress oflag=sync
```

写完后安全弹出，在终端上选 U 盘启动即可。

虚拟机测试：把 ISO 挂到光驱，或把 `.img` 当作磁盘附加。

---

## 启动之后

1. 进入中文登录界面，用 VDI 账号登录  
2. 需要装到本机硬盘：登录屏 Logo 连点五次 → 管理面板 → 安装  
3. 站点地址等配置见 [configure.md](configure.md)
