# 实验室安全约定

## 禁止入库

- 真实 IP、主机名（生产 / 实验室内网）
- SSH / Ravada / 数据库口令
- `scripts/lab.env`、任意 `.vv` 会话文件、私钥
- `tools/plink.exe` 等第三方二进制（本地自备）

## 正确做法

1. 从 `scripts/lab.env.example` 复制出 `scripts/lab.env` 并本地填写  
2. 发布用 `scripts/publish-lab.sh`，由环境变量写入 nginx 上的 `config.json`  
3. `admin_password_hash` 用 `mkpasswd -m sha-512` 生成后下发，仓库内保持为空或示例占位  
4. 镜像内 `admin` 账户默认锁定；需要控制台排障时通过构建环境变量 `THINOS_ADMIN_PASS` 设置  

## 若凭据曾进入 git 历史

轮换 lab SSH、Ravada 管理员、数据库口令，并视情况重写历史或作废旧会话文件。
