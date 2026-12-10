# 网启部署

## 目录建议

HTTP 根（示例 `/var/www/thinos`）：

```
thinos.squashfs          ← 来自 dist/thinos-*-amd64.squashfs
thinos-ui.tar
thinos-ui.tar.sha256
config.json              ← 按本站点改过的配置
vmlinuz
initrd.img
thinos.ipxe              ← 仓库 netboot/thinos.ipxe
tftp/undionly.kpxe       ← 可选，完整 PXE 时需要
tftp/ipxe.efi
```

样例 nginx / dnsmasq 见仓库 `netboot/`。

## iPXE

`netboot/thinos.ipxe` 默认使用 DHCP 的 `next-server`：

```
set thinos-base http://${next-server}/thinos
```

若 HTTP 不在 DHCP 下一跳，在 iPXE 提示符手动：

```
set thinos-base http://boot.example.com/thinos
chain ${thinos-base}/thinos.ipxe
```

## 验收

- 终端能拉到 squashfs 并进登录屏  
- 登录后能连上 `config.json` 里的 Ravada  
- 篡改 ui.tar 摘要时应回退内置界面（见验收单）
