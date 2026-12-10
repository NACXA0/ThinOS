# M0 — Ravada 2.4.6 API

日期：2026-12-10  
Front：实验室 `RAVADA_BASE`（默认本机 `http://127.0.0.1:8081`）  
管理员：由 `RAVADA_USER` / `RAVADA_PASS` 配置（**勿把真实口令写入本文档**）

## 已验证端点

| 步骤 | 方法 | URL | 结果 |
|------|------|-----|------|
| 登录 | POST form | `/login` (`login`,`password`) | **302** + `mojolicious` cookie |
| 当前用户 | GET | `/user.json` | 含当前用户 id/name |
| 列全部机器 | GET | `/list_machines.json` | 无机器时为 `[]` |
| 列用户机器 | GET | `/list_machines_user.json` | `[]` 或用户可见列表 |
| 列用户 | GET | `/list_users.json` | 含 admin、daemon 等 |
| 开机 | GET | `/machine/start/(:id).json` | 路由存在 |
| 下载显示 | GET | `/machine/display/(:driver)/(:id).vv` | driver=`spice` |

JSON POST `/login` 返回 200 HTML，**不可靠**；客户端必须用 **form POST**。

## 作废凭据

`rvd_back --change-password` 或删除用户后重建。复制出去的自动登录文件在改密后失效。

## 客户端落地

已写入 `ui/lib/ravada.sh`。探测脚本：`scripts/m0-ravada-spike.sh`（读取 `scripts/lab.env`）。
