# NovusLab 外进程后端约定（v0 · 准备冻结稿）

> 对齐 D21 · 细案见 [`../../docs/m0-engine-prep.md`](../../docs/m0-engine-prep.md)  
> 壳（Qt）⟷ 调试后端 / 扫描 worker：**不嵌 HWND**。  
> 实现默认复用 NovusDbg / ForgeLab **核心**；本文件定 **壳可见契约**。

> **现况（本机推进）**：`DebugBackendClient` 仍为进程内锚定桩；`ScanWorkerClient` **已接 `novus_scan`（61A）**；**D40** 允许同进程非 UI 工人线程过渡；**D42** Titan/Zydis 为 WC 内 vendor 拷贝；**D39** `detach`≠`stop`；传输 **D25/D28 parked**。  
> **思路切开**：G1 / G2 / G3 · L-调试 · L-扫描表。

## 传输

| 项 | M0 约定 |
|----|---------|
| 编码 | UTF-8 |
| 成帧 | **JSON Lines**：一条消息一行，无多行 JSON |
| 首选通道 | Windows **命名管道** |
| 管道名（建议） | `\\.\pipe\NovusLab.Debug.v0` · `\\.\pipe\NovusLab.Scan.v0` |
| 过渡 | A 可先同进程工人线程（D40）或 `nvheadless` **stdio**；稳后再统一管道（D28） |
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

进程形态：终态子进程 `nvheadless`（或薄包装）；过渡可同进程工人线程调 Titan（D40）。

### C → S（壳 → 后端）

| op | 载荷 | 说明 |
|----|------|------|
| `hello` | `{ role:"debug" }` | 握手 |
| `attach` | `{ pid?: number, path?: string }` | 二选一；**KillOnExit=false**（D39） |
| `detach` | `{}` | `DetachDebuggerEx`；**目标留活**（D39） |
| `stop` | `{}` | `StopDebug`；**可杀目标**；Init 主结束用此（D39） |
| `pause` | `{}` | 暂停 |
| `continue` | `{}` | 继续 |
| `stepOver` | `{}` | 步过（M0） |
| `setBp` | `{ addr: string }` | 简单地址断 |
| `delBp` | `{ addr: string }` | 可选 |
| `getRegs` | `{}` | 拉取寄存器快照 |
| `disasm` | `{ addr: string, count?: number }` | 默认 count=16 |
| `shutdown` | `{}` | 结束后端进程 |

**禁止**：把壳「脱离」单绑 `stop`；UI 线程跑 DebugLoop（P-A6）。

### S → C（后端 → 壳）

| op | 载荷 | 说明 |
|----|------|------|
| `ready` | `{ backend:"novus-headless", ... }` | 已启动可命令 |
| `attached` | `{ pid, path?, arch? }` | 附加成功 |
| `detached` | `{}` | |
| `stopped` | `{ rip, regs: object, reason? }` | 暂停快照 |
| `disasmResult` | `{ addr, lines: [{addr, text}] }` | |
| `log` | `{ line }` | 底栏 Log |
| `error` | `{ error }` | 底栏问题；附加失败必须 error + teardown（P-A9） |
| `state` | `{ debugging: bool, running?: bool }` | 可选同步 |

### 落点（D40 · 过渡）

```text
壳 UI ──协议形 API──► DebugBackendClient
                         │
                         ▼ 同进程工人线程（过渡）
                    Titan Attach/Init + DebugLoop
                         │
                         ▼ queued signals
                    UI 线程消费 stopped/error
```

迁外进程后：工人线程换成独立进程；**壳 API / 消息名尽量不动**。

### 多客户端（2026-12-21）

同一 `backend-v0` 服务可被 **Qt 皮**、**MCP Adapter**、将来 CLI 同时连接（读可多、写默认单写者）。拓扑与开源对照见 [skin-core-multiclient.md](../../docs/arch/skin-core-multiclient.md)。MCP **不应**长期以 GUI `McpBridge` 为唯一入口。

---

## 扫描 worker（P3 · 核心 = ForgeLab 语义）

进程形态：终态外进程 worker；过渡同进程工人 + `novus_scan`（D46 E1 / D48–D49）。  
**D46**：扫自开读柄（H1）；C++ 对齐 FL 语义，不链 `.pas`。

### C → S

| op | 载荷 | 说明 |
|----|------|------|
| `hello` | `{ role:"scan" }` | |
| `openProcess` | `{ pid: number }` | 与会话同一 pid（H1 仍自开柄） |
| `closeProcess` | `{}` | |
| `scanExact` | `{ value: string, type: "i32"\|… }` | **D47** 先 vtDword / i32 |
| `scanNext` | `{ ... }` | 加厚 |
| `cancel` | `{}` | → `TerminateScan` / `requestCancel` |
| `tableAdd` / `tableSet` / `tableFreeze` | … | 加厚 |
| `shutdown` | `{}` | |

### S → C

| op | 载荷 | 说明 |
|----|------|------|
| `ready` | `{ backend:"temporary-own-scan"\|"forgelab-memscan", ... }` | **须标明后端种类** |
| `scanStarted` | `{ jobId }` | |
| `progress` | `{ jobId, current?, total?, found? }` | **切走 A 仍推送（D16）** |
| `hits` | `{ jobId, rows: [{ addr, value? }], append?: bool }` | 可分批 |
| `scanDone` | `{ jobId, found: number }` | |
| `tableUpdated` | `{ rows: [...] }` | 可选 |
| `log` / `error` | 同调试 | |

### 后端种类字段（防假完整）

- `forgelab-memscan` — 复用 FL 核心（目标态）  
- `temporary-own-scan` — 当前 `novus_scan` C++ 语义对齐（D46 E1）  

---

## 壳内客户端状态（当前 → 目标）

| 类 | 当前 | 目标 |
|----|------|------|
| `DebugBackendClient` | 进程锚定（D33）；非 Titan | D40 工人 + Titan；再迁管道 |
| `ScanWorkerClient` | `startExactScan` + `cancel` → `novus_scan`（61A） | 外进程 worker；progress 加厚 |

---

## 非目标（v0）

- 嵌入 Novus/ForgeLab HWND  
- 驱动 / FLVM 开箱  
- 完整条件断点 / 指针扫 / AA / Lua 暴露  
- 保证 x32 与 x64 对等（可标债；优先 x64）

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 初稿 D21；远端 JSONL 冻结稿并入 |
| 2026-12-12 | D39：`detach`/`stop` 分列；Attach KillOnExit=false |
| 2026-12-12 | D40：同进程非 UI 工人线程过渡；D28 仍 parked |
| 2026-12-12 | merge：撞号远端 D23–D28 映射见 ledger 并入注记 |
