# 故障注入步骤（在实验室主机上手工执行）

1. **断网开机**：`virsh destroy thin-test; ip link set virbr0 down` 后启动 thin-test，应进登录屏并提示无网络。
2. **坏配置**：`echo broken > /var/www/thinos/config.json`，重启终端，应使用内置配置。
3. **错摘要**：篡改 `thinos-ui.tar.sha256` 首字节，应保留内置界面且管理面板显示 builtin。
4. **Ravada 宕机**：`systemctl stop rvd_back rvd_front`，登录应失败并显示 support_contact。
5. **重连**：会话中 `virsh suspend desktop` 再 `resume`，或断 spice 端口。
6. **小 U 盘**：准备 2GB 虚拟盘跑安装器，应拒绝。
7. **蓝牙适配器白名单**：在 config 写入 BT 适配器 VID/PID，确认过滤器仍拒绝 / 固定规则覆盖。
