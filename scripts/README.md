# 实验室脚本

| 脚本 | 作用 |
|------|------|
| `lab.env.example` | 凭据模板 → 复制为 `lab.env` |
| `sync-to-lab.ps1` | Windows → lab 同步代码；可选上传 `upstream/` 大文件 |
| `lab-bootstrap.sh` | lab 上安装 KVM / nginx / Ravada 等 |
| `grant-sudo.sh` | 给 lab 用户免密 sudo |
| `publish-lab.sh` | 从 `dist/` 发布 squashfs / ui.tar / config.json |
| `setup-ravada-admin.sh` | 配置 Ravada DB 与管理员 |
| `probe-ravada.sh` / `m0-ravada-spike*.sh` | API 探测 |
| `fix-desktop-vm.sh` | 重建测试桌面 VM |

用户要找 **ThinOS 成品** → [`../dist/`](../dist/)  
上游 ISO → [`../upstream/`](../upstream/)  
自构建说明 → [`../docs/build/`](../docs/build/)  

凭据约定见 [security-notes.md](../docs/develop/security-notes.md)。
