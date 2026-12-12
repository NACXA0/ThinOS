# 错误页场景目录

错误卡结构固定（图标 + 标题 + 一行说明 + 日志/重试）。**标题随场景变化**，不再统一写「错误」；默认不展示「请联系管理员」（仅当配置 `support_contact` 且非该默认文案时显示）。

| 场景 | 标题 | 说明 | 图标倾向 | 触发 |
|------|------|------|----------|------|
| 网络/Broker | 无法连接服务器 | 请检查网络（与系统时间）后重试 | network-offline | connect 失败、walk |
| 无桌面 | 暂无桌面 | 当前账号没有可连接的虚拟机 | computer | NEED_SELECT 空列表之外的无 VM |
| 显示通道 | 显示失败 | 无法获取桌面连接信息，请重试 | video-display | vv 获取失败 |
| 会话断开 | 会话已断开 | 自动重连已用尽，可手动重试 | media-playback | viewer 退出且重连耗尽 |
| 查看器 | 无法打开桌面 | 本地查看器未能启动 | media-playback | remote-viewer 启动失败 |
| 连接进程 | 连接失败 | 本机无法启动连接 / 进程失败 | dialog-error | pipe/spawn |
| 协议码 | 连接失败 | 服务端返回的简短 code | dialog-error | RESULT 非 OK |

日志区：默认折叠；内容为 journalctl（thinos）+ 场景摘要，无则占位探针行。
