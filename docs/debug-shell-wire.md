# NovusLab · 调试接壳（D41/D43 · D50）

> **本刀**：壳链 `novus_engine`；工人线程 Titan attach；首停 A 区 Zydis 反汇+寄存器；continue；D39 两出口。  
> **不做**：断点 UI · InitDebugW · 扫加厚 · 外进程 · UI 线程 DebugLoop  
> 父：D41 · D43 · D40 · D39 · D42/D44（编通已过）  
> 对照：G1 · [line-L-debug.md](line-L-debug.md) · [engine-vendor-copy.md](engine-vendor-copy.md)

## 1. 现况（壳 · 证据）

| ID | 用户可见 | 代码事实 |
|----|----------|----------|
| S1 | 附加成功后像「已调试」 | `SessionPhase` 仅有 `Running`=锚定；**无** `DebugRunning` |
| S2 | A 区反汇/寄存器空或桩 | `DebugModePage` 无 `stopped` 刷新 API |
| S3 | 继续/暂停/步过禁用 | `MainWindow` 工具栏三键 `setEnabled(false)` |
| S4 | 无「进入调试」 | D43 文档有；壳无入口 |
| S5 | 脱离=锚定脱离 | 未分 `detach`/`stop`（D39） |
| S6 | 引擎已编，壳 exe **未**链 Titan/Zydis | CMake 只编 `novus_engine`，未 `target_link` 进 `NovusLab` |

## 2. 流程说明（改后）

```text
已锚定（Running）
  → 点「进入调试」
  → SessionPhase::DebugRunning（或首停直接 Paused）
  → 非 UI 工人：AttachDebugger(pid, KillOnExit=false, …) + DebugLoop（D40）
  → 首停：GetContextDataEx → Zydis 反汇 @ IP + 寄存器 → 投递 UI → Paused
  → 「继续」真接 Titan Run；「步过」可骨架（日志/灰）
  → 「脱离」DetachDebuggerEx → 目标留活 → Disconnected（D17）
  → 「停止调试」StopDebug → 可杀 → Disconnected
  → Attach 失败：问题态 + teardown；不进假 Paused（P-A9）
```

## 3. 接线契约（待执行 · 64A）

| 点 | 约定 | 取自 / 依据 |
|----|------|-------------|
| 态 | 新增 `SessionPhase::DebugRunning`；`Paused` **仅**调试停住 | D41 · 会话契约 §2.1 |
| 入口 | 已锚定后工具栏/A 区 **「进入调试」** | D43 |
| CMake | `NovusLab` **link** Titan/zydis（与 D44 目标一致；DLL 部署） | D42 · S6 |
| 后端 | `DebugBackendClient::enterDebug` / `continueDebug` / `detachDebug` / `stopDebug`；工人线程 | D40 · backend-v0 |
| KillOnExit | **false** | D39 |
| 首停 UI | `DebugModePage::setStoppedSnapshot(disasmLines, regsText)` | D41 50B |
| 工具栏 | DebugRunning/Paused 时启用继续；步过可先骨架 | D43 |
| 出口 | 菜单/钮：**脱离** vs **停止调试** 分列 | D39 |
| 与扫 | 调试中仍可切 B；扫柄 H1 自开（已接） | D16 · D46 |

## 4. 验收

| 过 | 不过 |
|----|------|
| 锚定后点进入调试 → 能停住或诚实失败 | 只改文案仍无 Titan |
| A 区可见 IP 附近反汇 + 寄存器 | 只有日志「已附加」 |
| 继续能跑再停（或诚实） | 继续无效果 |
| 脱离后目标进程仍活 | 脱离=杀进程 |
| UI 线程不跑 DebugLoop | 卡死 UI |
| Release 壳编过且链上引擎 | 只改 Session 枚举 |

## 5. 本刀不做（仍可见）

断点 UI · Init 打开调试 · Source/Graph/Trace · 条件断点 · D28 传输 · NextScan

## 6. 待办

| 顺序 | 项 |
|------|-----|
| 0 | 本文 + D50 |
| 1 | **执行**接壳（64A）→ **已落地编过** |
| 2 | 手测进入→反汇→脱离/停止 → **OK（2026-12-12）** |
| — | D53 StepOver / D54 SoftBP **手测 OK**；Init/条件仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 63A/D50：调试接壳契约；待执行 64A |
| 2026-12-12 | 64A：`DebugRunning` + Titan attach 工人 + 首停反汇/寄存器 + continue/detach/stop；Release 编过 |
| 2026-12-12 | 手测 OK：进入调试→反汇→脱离/停止 |
