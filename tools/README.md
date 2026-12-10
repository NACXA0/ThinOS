# 开发机辅助工具

## PuTTY 命令行（Windows）

`lab.ps1` / `put.ps1` / `scripts/sync-to-lab.ps1` 需要本目录下的：

- `plink.exe`
- `pscp.exe`

请从 [PuTTY 官网](https://www.chiark.greenend.org.uk/~sgtatham/putty/latest.html) 下载，放到本目录。这些 `.exe` **不入库**。

## 实验室凭据

1. 复制 `scripts/lab.env.example` → `scripts/lab.env`
2. 填写 `LAB_HOST` / `LAB_USER` / `LAB_PASS` / `LAB_HOSTKEY` 等
3. PowerShell 脚本会自动加载 `scripts/lab.env`

获取 host key：

```powershell
.\tools\plink.exe -ssh USER@HOST
# 首次连接会打印 SHA256:...，写入 lab.env 的 LAB_HOSTKEY
```
