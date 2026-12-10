# ThinOS GUI ↔ ravada-connect 协议

## 通道

| 通道 | 用途 |
|------|------|
| stdout | 机器列表行 `id\|name\|status`、`.vv` 路径、`OK` / `NEED_SELECT` 等兼容文本 |
| **fd 3** | 机器可读协议：`PHASE` / `RESULT`（GUI 只信这里做分支） |
| **fd 4**（`--pass-fd`） | 密码明文，写完即关；**禁止**出现在 argv / 环境变量 / 日志 |
| stderr | 仅人类日志 |

未打开 fd 3 时连接仍继续，GUI 阶段文案停在第一句。

## 行格式（版本 1）

```
PHASE 1 auth|machines|start|display
RESULT 1 AUTH_FAIL|NETWORK|NO_MACHINES|VV_FAIL|NEED_SELECT|OK
```

- `PHASE 1 start` 可在等待显示文件时每 15 秒重复发送（心跳，语义不变）。
- 退出码保持：`10` 网络、`11` 认证、`13` 未找到/VV、`30` 需选择。

## GUI 看门狗

- **静默**：距上一条 `PHASE` 超过 **60 秒** → 杀进程组 → 回登录屏。
- **`start` 绝对上限**：**10 分钟**（心跳不能无限延长）。
- 取消钮与超时同样 `setsid` 杀进程组，回登录屏，不进 ERROR。

## AUTH 分流

| 场景 | 行为 |
|------|------|
| 首次登录 `AUTH_FAIL` | 回 LOGIN，清空密码，红字；连续 3 次附联系方式 |
| 重连路径 `AUTH_FAIL` | 回 LOGIN，「登录凭据已失效」；**不计**重试次数 |
| 网络 / 无 VM / VV / 非 AUTH 重连用尽 | ERROR 屏 |

## 凭据纪律

1. `ravada-connect --pass-fd N`，密码从该 fd 读入。
2. 向 Ravada 的 POST body 用 `curl --data-binary @-`，避免 `-d` 进 `ps`。
3. GtkEntry 复制后立刻清空；失败/取消/回登录/`explicit_bzero` 清自有缓冲。
