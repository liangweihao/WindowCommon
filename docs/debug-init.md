# NovusLab · Init 打开调试（D55 · ★A+★B **手测 OK**）

> **主题**：把「打开文件调试」从只记路径，接到【NovusDbg】`InitDebugW` 真开进程调试。  
> **宿主标（D34§7）**：本刀对齐 **【NovusDbg】** 打开调试；**不是**【ForgeLab】扫表。  
> **已拍 ★A+★B**：exe Init + 系统断首停 + cmdline/cwd 对话框 → **手测 OK**。  


> **父**：36A 只记路径 · D39 Init 主 Stop · D50 Attach 已通 · G1 · [line-L-debug.md](line-L-debug.md)  
> **取自【NovusDbg】**：`cbDebugInit` → `InitDebugW(file,cmd,dir)` → `DebugLoop`；系统断/入口停住（`UE_CH_SYSTEMBREAKPOINT` 等）。  
> **【自有】**：壳文件对话框 / `pendingDebugPath` / 工人线程闸（复用 `enterStopGate`）。  
> **不做（本刀）**：DLL loader · cmdline/cwd 表单（=B 后）· StepInto · 条件断点 · D28

## 1. 现况（编号）

| ID | 可见/可知 | 依据 | 宿主标 |
|----|-----------|------|--------|
| S1 | 「打开文件调试」只 `setPendingDebugPath`，问题态写未接通 | `SessionState` / `MainWindow` | 【自有】36A |
| S2 | Attach 路径：`AttachDebugger`+回调首停+闸 已手测 OK | D50 | 【NovusDbg】 |
| S3 | Titan 已链：`InitDebugW`；**不**内含 DebugLoop（与 Attach 不同） | `TitanEngine.Debugger.cpp` | 【NovusDbg】 |
| S4 | D39：Init 打开的进程主结束宜 **Stop**；Attach 关窗默认脱离 | ledger D39 | 【自有】相对宿主改口 |
| S5 | 会话尚无「Init 会话」与「仅锚定」的清晰二次入口文案 | 空态页 | 【自有】 |

## 2. 评测

| ID | 评 | 为何 |
|----|----|------|
| S1 | 不可接受（本轮目标） | 钮在、能力假 |
| S2 | 可接受 | 可复用工人+闸+快照 |
| S3 | 须设计 | 须 `InitDebugW` 后再 `DebugLoop`；首停靠自定义 handler |
| S4 | 可接受 | 出口语义已拍，实现时遵守 |
| S5 | 别扭 | 打开后用户不知点哪开搞 |

## 3. 距离

缺的是：**选 exe → InitDebugW → DebugLoop → 系统断/首停刷反汇 → 与现有继续/步过/SoftBP 同闸**。  
不是缺文件选择器。

## 4. 现在 / 优化后

**现在**：打开文件只记路径并提示未接通；调试只能「附加已有进程 → 进入调试」。

**优化后**：打开 exe（或已有 pending）→ 真创建并调试 → 首停见反汇；继续/步过/下断可用；结束主用「停止调试」。

### 流程说明（改后）

```text
空态 / 菜单「打开文件调试」
  → 选 *.exe（本刀 DLL 诚实拒绝或后刀）
  → 工人：InitDebugW(path, cmd?, dir?) → 失败问题态
  → SetCustomHandler(SYSTEMBREAKPOINT) → DebugLoop
  → 系统断回调 → enterStopGate（「Init 首停」）
  → 会话：记新 pid/路径；DebugRunning→Paused
  → 继续 / 步过 / SoftBP 同 D50/D53/D54
  → 主出口「停止调试」StopDebug（D39）；脱离仍可（慎用）
分叉：
  · 已在调试 → 拒绝或先脱离
  · Init 失败（权限/不存在）→ 不进假 Paused
  · 仅 pending、未点开始 → 可加「开始调试此文件」或打开即开搞（见选型）
```

## 5. 邻域一瞥

| 未磨的面 | 不管会怎样 | 建议 |
|----------|------------|------|
| 【NovusDbg】StepInto | 无步入 | 仍可见 |
| 【NovusDbg】DLL 调试 | 打开 dll 失败或误当 exe | 本刀拒 dll |
| cmdline / cwd UI | 只能空命令行 | 本刀可后加厚 |
| 【ForgeLab】扫 | 无关 | 不碰 |
| D16 | 未专项 | 可并行手测 |

## 6. 范围（★A **已确认** · B **后刀**）

| 项 | 约定 | 宿主标 |
|----|------|--------|
| `InitDebugW(exe,空,空)` + `DebugLoop` + 系统断首停；打开即开搞；DLL 拒；D39 | **★A 本刀** | 【NovusDbg】+【自有】闸 |
| 命令行 / 工作目录 UI | **★B 本刀** | 【NovusDbg】`init` 参数面 |
| DLL loader / StepInto / 条件断点 | 仍可见更后 | 【NovusDbg】 |

## 7. 验收（拍板后）

| 过 | 不过 |
|----|------|
| 选 exe → 新进程被调试且首停有反汇 | 仍只记路径 |
| 继续/步过/SoftBP 仍可用 | Init 专用半残栈 |
| Init 失败诚实问题态 | 假 Paused |
| UI 不跑 DebugLoop | 卡死壳 |
| 停止调试能收束 | 僵尸调试会话 |

## 8. 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | ★A 开搞+手测 → **OK** |
| 4 | ★B cmdline/cwd → **手测 OK** |
| — | DLL loader / StepInto 仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D55 开磨：【NovusDbg】Init；★A=exe 即开搞+系统断首停 |
| 2026-12-12 | 用户确认 ★A；明示 B（cmdline/cwd）后面再搞 |
| 2026-12-12 | 开搞：`enterInitDebug` + SYSTEMBREAKPOINT + 打开即 Init |
| 2026-12-12 | ★A 手测 OK；开搞 ★B cmdline/cwd |
| 2026-12-12 | ★B：参数对话框 + InitDebugW(cmd,dir) |
| 2026-12-12 | ★B 手测 OK |
