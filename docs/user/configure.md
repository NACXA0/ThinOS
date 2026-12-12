# 配置 ThinOS

站点配置是一份 JSON，运行时由 HTTP 下发（也可打进镜像占位）。完整字段样例：

[`netboot/config.json.example`](../../netboot/config.json.example)

## 必改项

| 字段 | 含义 |
|------|------|
| `ravada_url` | Ravada 门户地址 |
| `config_url` / `ui_url` / `ui_sha256_url` | 本站点自指 URL，供终端拉配置与文案 |
| `support_contact` | 登录失败多次后展示的联系方式 |
| `admin_password_hash` | 管理面板口令（sha-512 哈希） |

生成哈希：

```bash
mkpasswd -m sha-512 '你的强密码'
```

## 常用可选项

- `default_profile`：`office` / `media` / `poor` / `design`（画面场景）  
- `idle_minutes`：空闲锁屏分钟数（`0` = 从不）  
- `idle_suspend_minutes`：空闲挂起；`0` 保持屏蔽 suspend  
- `lid_lock`：合盖时锁定本机  
- `timezone` / `ntp`：时区与 NTP 服务器  
- `usb_default_policy`：`local` / `redirect` / `deny`  
- `usb_allow`：USB 重定向白名单（`vendor`/`product`）  
- `allow_shutdown` / `allow_reboot`：登录屏电源按钮  
- `ravada_url`：也可由管理「连接」页测试成功后写入本机 overlay  

管理面板各页控件为即时应用（助手脚本 + overlay），语义见 [ui-semantics.md](../design/ui-semantics.md)。

改文案或样式但不想重做整盘镜像时，只更新 `thinos-ui.tar` 并刷新 sha256 即可。
