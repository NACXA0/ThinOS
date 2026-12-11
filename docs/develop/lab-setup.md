# 实验室环境

## 重要约束

**WSL 与 VMware 嵌套虚拟化不要同时硬扛。** 进 lab 实验前建议：

```powershell
wsl --shutdown
```

构建与全链路测试在开启嵌套虚拟化的 Debian lab VM 内完成；Windows 侧用 SSH + virt-viewer。

## Design/Build 互斥

Penpot（Design）与镜像构建（Build）**禁止同开**：

| 模式 | 环境 | 做什么 | 不做什么 |
|------|------|--------|----------|
| **Design** | WSL + Docker Penpot（`localhost:9001`） | 改稿、导出基线到 `assets/design-baseline/`、写 acceptance / 离线门禁 | `mmdebstrap` / `nspawn` / `make gui\|image` |
| **Build** | VMware Debian 嵌套虚拟化；仓库在 **VM 本地 ext4** | `make gui/image/ui/media/check`、walk-states、compare-baseline、lab | 依赖在线 Penpot；在共享盘上跑 mmdebstrap |

切换到 Build：

1. 确认基线已提交（段 A：`d1–d4`）
2. 停止 Penpot 容器并退出 / `wsl --shutdown`
3. 开启 VMware 嵌套，启动 Debian 构建机
4. 在 VM **本地 ext4** 路径 `git pull`
5. 回复代理：**「已切 Build」**

切回 Design（仅当必须改 Penpot）：

1. 关闭或停用嵌套 VM
2. 启用 WSL，启动 Penpot
3. 回复：**「已切 Design」** → 重导基线并提交 → 再切 Build

离线可跑（不切 VM）：`tests/check-ui-copy.sh`、`check-admin-ia.sh`、`check-baseline-present.sh`。  
验收真源：git 内基线 + [penpot-acceptance.md](../design/penpot-acceptance.md)，见 [screen-map.md](../design/screen-map.md)。

## 拓扑（一机三角色）

```
Windows 宿主机
├── WSL2 (可选) ──────── 文档 / 轻量编辑
└── VMware VM「lab」(Debian, 嵌套虚拟化)
      ├─ libvirt/KVM ──── Ravada + 测试 VDI
      ├─ nginx / iPXE ─── 网启发布
      └─ thin-client 测试 VM
```

## 凭据与安全

1. 复制 `scripts/lab.env.example` → `scripts/lab.env`
2. 填写 `LAB_HOST`、`LAB_USER`、`LAB_PASS`、`LAB_HOSTKEY`、`RAVADA_*`
3. **`scripts/lab.env` 已加入 `.gitignore`，禁止提交**
4. Windows 侧 `tools/plink.exe` / `pscp.exe` 自行下载（见 [tools/README.md](../../tools/README.md)）

曾经写进仓库的实验室 IP / 口令已全部剥离；若仓库曾对外分享，请**立即轮换** lab SSH 与 Ravada 管理员口令。

## 一次性引导

在 lab 控制台以 root：

```bash
LAB_USER=youruser bash /path/to/thinos/scripts/grant-sudo.sh
# 配置好 scripts/lab.env 后：
sudo bash ~/thinos/scripts/lab-bootstrap.sh
```

大文件（ISO / qcow2 / Ravada deb）放到 lab 的 `~/upstream/`（与仓库 [`upstream/`](../../upstream/) 对应），说明见该目录 README。ThinOS 成品在 [`dist/`](../../dist/)。

## 快 / 慢回路

- **快**：在已有环境上改 `ravada-connect`，直接打 Ravada API → `remote-viewer`
- **慢**：`make image` → publish → iPXE / 测试 VM 全链路

日常可用 iPXE ISO 链式加载 HTTP 上的脚本，完整 DHCP/PXE 仅验收时跑一遍。

## 常见坑

| 坑 | 对策 |
|----|------|
| lab 内无 `/dev/kvm` | VMX 打开 `vhv.enable` |
| WSL 占内存过大 | `.wslconfig` 限制内存 |
| NAT 难做 DHCP | LAN Segment，或 iPXE ISO 绕开 |
