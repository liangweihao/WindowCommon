# NovusLab 外进程后端约定（v0 · 准备冻结稿）

> 对齐 D21 / D23 / D24 · 细案见 [`../../docs/m0-engine-prep.md`](../../docs/m0-engine-prep.md)  
> 壳（Qt）⟷ 调试后端 / 扫描 worker：**不嵌 HWND**。  
> 实现默认复用 NovusDbg / ForgeLab **核心**；本文件只定 **壳可见契约**。

## 传输

| 项 | M0 约定 |
|----|---------|
| 编码 | UTF-8 |
| 成帧 | **JSON Lines**：一条消息一行，无多行 JSON |
| 首选通道 | Windows **命名管道** |
| 管道名（建议） | `\\.\pipe\NovusLab.Debug.v0` · `\\.\pipe\NovusLab.Scan.v0` |
| 过渡 | A 可先对接 `nvheadless` **stdio**（文本命令），由壳适配器译成下列 JSON；稳后再统一管道 |
| 心跳 | 可选 `{"v":0,"op":"ping"}` → `{"v":0,"op":"pong","ref":...}` |

## 公共字段

| 字段 | 类型 | 说明 |
|------|------|------|
| `v` | number | 协议版本，M0 = `0` |
| `op` | string | 操作名 |
| `id` | string/number | 请求方生成；响应带 `ref` = 该 id |
| `ok` | bool | 响应是否成功 |
| `error` | string | 失败时人话原因（可进底栏「问题」） |

---

## 调试后端（P1 · 核心 = NovusDbg）

进程形态：子进程 `nvheadless`（或薄包装），内部调 `Dbg*` / 命令系统。

### C → S（壳 → 后端）

| op | 载荷 | 说明 |
|----|------|------|
| `hello` | `{ role:"debug" }` | 握手 |
| `attach` | `{ pid?: number, path?: string }` | 二选一；同一会话 pid |
| `detach` | `{}` | 脱离 |
| `pause` | `{}` | 暂停 |
| `continue` | `{}` | 继续 |
| `stepOver` | `{}` | 步过（M0） |
| `setBp` | `{ addr: string }` | 简单地址断；addr 十六进制字符串如 `"0x7FF..."` |
| `delBp` | `{ addr: string }` | 可选 |
| `getRegs` | `{}` | 拉取寄存器快照 |
| `disasm` | `{ addr: string, count?: number }` | 默认 count=16 |
| `shutdown` | `{}` | 结束后端进程 |

### S → C（后端 → 壳）

| op | 载荷 | 说明 |
|----|------|------|
| `ready` | `{ backend:"novus-headless", ... }` | 已启动可命令 |
| `attached` | `{ pid, path?, arch? }` | 附加成功 |
| `detached` | `{}` | |
| `stopped` | `{ rip, regs: object, reason? }` | 暂停快照；regs 键名后端可先给子集（rax/rip/…） |
| `disasmResult` | `{ addr, lines: [{addr, text}] }` | |
| `log` | `{ line }` | 底栏 Log |
| `error` | `{ error }` | 底栏问题 |
| `state` | `{ debugging: bool, running?: bool }` | 可选同步 |

### 适配备注

- 现网 `nvheadless` 以 **stdin 文本命令** 为主；允许 `DebugBackendClient` 内做 **JSON↔命令** 翻译，不强制第一天改 Novus 内核。  
- 若翻译层过脆，再在 headless 加 `--nl-jsonl`（仍只调 `Dbg*`）。

---

## 扫描 worker（P3 · 核心 = ForgeLab）

进程形态：外进程 worker；**内部优先 `TMemScan` / addresslist**（见准备文档 §4）。  
壳不得假设「自研扫」；自研仅临时且协议不变。

### C → S

| op | 载荷 | 说明 |
|----|------|------|
| `hello` | `{ role:"scan" }` | |
| `openProcess` | `{ pid: number }` | 与会话同一 pid |
| `closeProcess` | `{}` | |
| `scanExact` | `{ value: string, type: "i32"\|"i64"\|"f32"\|"f64"\|"bytes", ... }` | M0 至少一种常用类型（建议先 `i32`） |
| `scanNext` | `{ ... }` | 可选；M0 可后置 |
| `cancel` | `{}` | → `TerminateScan` |
| `tableAdd` | `{ addr: string, type?, value? }` | 结果 → 地址表 |
| `tableSet` | `{ addr: string, value: string }` | 改值 |
| `tableFreeze` | `{ addr: string, on: bool }` | 锁定 |
| `shutdown` | `{}` | |

### S → C

| op | 载荷 | 说明 |
|----|------|------|
| `ready` | `{ backend:"forgelab-memscan"\|"temporary-own-scan", ... }` | **须标明后端种类** |
| `scanStarted` | `{ jobId }` | |
| `progress` | `{ jobId, current?, total?, found? }` | **切走 A 仍推送（D16）** |
| `hits` | `{ jobId, rows: [{ addr, value? }], append?: bool }` | 可分批 |
| `scanDone` | `{ jobId, found: number }` | |
| `tableUpdated` | `{ rows: [...] }` | 可选整表快照 |
| `log` / `error` | 同调试 | |

### 后端种类字段（防假完整）

`ready.backend`：

- `forgelab-memscan` — 复用 FL 核心（目标态）  
- `forgelab-hosted` — 寄生 FL 自动化  
- `temporary-own-scan` — 仅 P4 闸门后；必须同步准备文档刺探日志  

---

## 壳内客户端状态（当前 → 目标）

| 类 | 当前 | 目标 |
|----|------|------|
| `DebugBackendClient` | `connectStub` / `detachStub` | 连管道或 stdio 适配；API 对齐上表 |
| `ScanWorkerClient` | `startExactScanStub` 定时假结果 | 真 worker；保留信号名可渐进改 |

协议稳定前可仍进程内假后端，但 **op 名与本文件对齐**，避免以后再破一次。

---

## 非目标（v0）

- 嵌入 Novus/ForgeLab HWND  
- 驱动 / FLVM 开箱  
- 完整条件断点 / 指针扫 / AA / Lua 暴露  
- 保证 x32 与 x64 对等（可标债；优先 x64）
