# NovusLab 外进程后端约定（草稿 · D21 · D39 · D40）

壳（Qt）⟷ 调试后端 / 扫描 worker：**不嵌 HWND**。传输待定（命名管道 / TCP localhost / stdio JSONL）— **D25/D28 parked**，须专项 `磨合 传输`。

> **现况**：壳内 `DebugBackendClient` 仍为进程内桩；`ScanWorkerClient` **假桩**（D49 契约已细，待换真 `novus_scan`）；**D40** 同进程非 UI 工人线程过渡；**D42** Titan/Zydis 为 WC 内 vendor 拷贝（不外指改 Novus 主树）。  
> **思路切开**：G1 [core-tech-novus-debug.md](../../docs/core-tech-novus-debug.md) · G2 [core-tech-forgelab-scan.md](../../docs/core-tech-forgelab-scan.md) · G3 [core-tech-reuse-boundary.md](../../docs/core-tech-reuse-boundary.md)。  
> **出口语义**：D39 — `detach`≠`stop`。  
> **待办**：过渡落地后仍须迁外进程；B 真扫按能力线展开，非与 A 双轨抢工。

## 调试后端（P1）

| 方向 | 消息（拟） | 宿主/Titan 锚（G1） | 产品备注 |
|------|------------|-------------------|----------|
| C→S | `attach { pid }` | `AttachDebugger(pid, KillOnExit, DebugInfo, cb)` | **KillOnExit=false**（D39）；相对宿主 `true` |
| C→S | `init { path, cmd?, dir? }` | `InitDebugW(...)` | 打开文件主路径；与 attach 分消息 |
| C→S | `detach` | `DetachDebuggerEx`（`cbDebugDetach`） | **目标留活**（D39） |
| C→S | `stop` | `StopDebug`（`cbDebugStop`；可 `TerminateProcess`） | **可杀目标**；Init 主结束用此 |
| C→S | `pause` / `continue` / `stepOver` | 运行控制命令族 | |
| C→S | `setBp { addr }` | 简单断点 | |
| S→C | `stopped { rip, regs }` | 暂停快照（M0 A） | |
| S→C | `log` / `error` | 日志；附加失败必须 error + teardown（P-A9） | |

**禁止**：把壳「脱离」单绑 `stop`；UI 线程跑 DebugLoop（P-A6）。

## 落点（D40 · 过渡）

```text
壳 UI ──协议形 API──► DebugBackendClient
                         │
                         ▼ 同进程工人线程（过渡）
                    Titan Attach/Init + DebugLoop
                         │
                         ▼ queued signals
                    UI 线程消费 stopped/error
```

迁外进程后：工人线程换成独立进程；**壳 API / 消息名尽量不动**。D28 拍定传输时再写链路，不把本过渡写成终态图。

## 扫描 worker（P3）

> **D46**：扫自开读柄（H1）；C++ 对齐 FL 语义（E1）。**D47** 第一刀：`scanExact` + `cancel` + progress/hits/done；NextScan/表改冻后刀。

| 方向 | 消息（拟） | ForgeLab 锚（G2） | D47 |
|------|------------|-------------------|-----|
| C→S | `scanExact { pid, value, type }` | `firstscan(soExactValue, vtDword\|…)`；pid=会话 | **本刀**（先 vtDword） |
| C→S | `cancel` | `TerminateScan` | **本刀** |
| S→C | `progress` / `hits[]` / `done` | GuiUpdateRoutine；切 A 仍推（D16） | **本刀**（换假桩） |
| C→S | `nextScan` 等 | `NextScan` | 加厚 |

协议稳定后再拆 exe；禁止 HWND 嵌宿主。裁决见 G3。

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 初稿 D21 |
| 2026-12-12 | D39：`detach`/`stop` 分列；Attach KillOnExit=false |
| 2026-12-12 | D40：同进程非 UI 工人线程过渡；D28 仍 parked |
