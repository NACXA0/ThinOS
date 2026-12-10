# 实验室环境

## 重要约束

**WSL 与 VMware 嵌套虚拟化不要同时硬扛。** 进 lab 实验前建议：

```powershell
wsl --shutdown
```

构建与全链路测试在开启嵌套虚拟化的 Debian lab VM 内完成；Windows 侧用 SSH + virt-viewer。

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
