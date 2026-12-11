# NovusLab 外进程后端约定（草稿 · D21）

壳（Qt）⟷ 调试后端 / 扫描 worker：**不嵌 HWND**。传输待定（命名管道 / TCP localhost / stdio JSONL）。

## 调试后端（P1）

| 方向 | 消息（拟） | 说明 |
|------|------------|------|
| C→S | `attach { path\|pid }` | 附加 |
| C→S | `detach` | 脱离 |
| C→S | `pause` / `continue` / `stepOver` | 运行控制 |
| C→S | `setBp { addr }` | 简单断点 |
| S→C | `stopped { rip, regs }` | 暂停快照 |
| S→C | `log` / `error` | 日志 |

## 扫描 worker（P3）

| 方向 | 消息（拟） | 说明 |
|------|------------|------|
| C→S | `scanExact { pid, value, type }` | M0 精确值 |
| C→S | `cancel` | 取消 |
| S→C | `progress` / `hits[]` / `done` | 切走 A 时仍推送（D16） |

壳内 `DebugBackendClient` / `ScanWorkerClient` 当前为进程内桩，协议稳定后再拆 exe。
