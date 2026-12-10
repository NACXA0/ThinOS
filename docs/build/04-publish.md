# ④ 发布

## 发布到网启目录

```bash
# 本机 nginx 示例
sudo make publish PUBLISH_HOST=localhost PUBLISH_PATH=/var/www/thinos
```

或使用实验室脚本（读取 `scripts/lab.env` 写 `config.json`）：

```bash
sudo bash scripts/publish-lab.sh
```

然后按 [../user/deploy-netboot.md](../user/deploy-netboot.md) 验证终端能否启动。

## 做成「用户可下载」的包

建议对外提供：

- `thinos-*-install.iso`、`thinos-*-usb.img`、`thinos-*.squashfs`  
- `MD5SUMS` / `SHA256SUMS`  
- 指向 [../release/v0.1.md](../release/v0.1.md) 与 [../user/media.md](../user/media.md)

上传到 RustFS 示例：

```bash
rc alias set thinos https://rustfs.example.com ACCESS_KEY SECRET_KEY
rc object copy --recursive dist/ thinos/thinos-releases/v0.1/
```

**不要**把 `upstream/` 里的 Debian ISO 当作 ThinOS 发布。
