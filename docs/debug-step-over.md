# NovusLab · 调试加厚 · StepOver（D53 / ★A 已落地）

> **主题**：D50 之后运行控制加厚——「步过」从骨架变成 Titan 真接。  
> **已拍 ★A**：仅 StepOver 真接 + 二次停住刷快照；断点 UI / Init / StepInto **仍可见待办**。  
> **父**：D43（step 骨架）· D50 手测 OK · G1 · [line-L-debug.md](line-L-debug.md) · [debug-shell-wire.md](debug-shell-wire.md)  
> **不做（默认仍可见）**：断点 UI · InitDebugW · StepInto 独立钮 · Source/Graph · 条件断点 · D28  
> **硬约束**：UI 线程禁 DebugLoop（P-A6）；StepOver 须在调试事件停住语境（闸上），非软暂停瞎调。

## 1. 现况（编号）

| ID | 可见/可知 | 依据 |
|----|-----------|------|
| S1 | 「步过」闸上真接 Titan；软暂停诚实拒绝 | `stepOver` + `GateAction::StepOver` |
| S2 | 继续真接；暂停=软暂停（I2.1） | `continueDebug` / `pauseDebug` |
| S3 | 首停 / API SoftBP 命中走闸 `blockAtHitUntilGate`；闸动作仅 Continue/Detach/Stop | `DebugBackendClient` |
| S4 | Titan 已链：`StepOver(TITANCBSTEP)` 可用 | `TitanEngine.h` |
| S5 | A 区断点列表仍是「本刀不做」桩 | `DebugModePage` |
| S6 | 扫链 D49/D51/D52 手测 OK；本轮加厚 A | 账本 |

## 2. 评测

| ID | 评 | 为何 |
|----|----|------|
| S1 | 不可接受（加厚目标） | 用户以为能步，实际空跑 |
| S2 | 可接受 | 运行/软停已有底座 |
| S3 | 别扭但可用 | 缺 Step 闸动作 → 二次停住路径未开 |
| S4 | 可接受 | 核侧能力已在，差接线 |
| S5 | 可接受（本轮可挂起） | 断点 UI 另刀；I3 已有隐式 SoftBP |
| S6 | 可接受 | B 不抢本轮 |

## 3. 距离

缺的是：**Paused（闸上）→ Titan StepOver → 下一步停住刷新反汇/寄存器**。  
不是缺钮，也不是缺引擎符号。

## 4. 现在 / 优化后

**现在**：进入调试能停、能继续、能脱离；点「步过」只有日志。CALL 上无法一键跨过。

**优化后**：停住时点「步过」→ IP 前进到下一条（CALL/REP 跨过）→ A 区再刷快照；失败诚实问题态。

### 流程说明（改后主路径）

```text
调试已停在闸上（首停或命中闸 · Paused）
  → 点「步过」
  → 工人：闸动作 StepOver → Titan::StepOver(stepCb)
  → DebugLoop 跑到单步/一次性断命中
  → stepCb → 再投递快照 + 再进闸（同 blockAtHit 模式）
  → 用户可继续 / 再步过 / 脱离 / 停止
分叉：
  · 未调试 / 非 Paused → 底栏问题，不调 Titan
  · 仅软暂停（ThreaderPause）→ 本刀诚实拒绝（须先有调试事件停住；或后刀磨软停→闸）
  · StepOver 武装失败 → 日志 + 问题态，留在原停住
```

## 5. 邻域一瞥

| 未磨的面 | 不管会怎样 | 建议 |
|----------|------------|------|
| 简单断点 UI | 只能靠 I3 API 探针停 | 本轮挂起；另刀 |
| StepInto | 无「步入」钮 | 仍可见；本刀不做 |
| D16 扫中切 A | 契约在未专项验 | 可手测并行，不挡本刀 |
| Init 打开调试 | 仍只能附加已有进程 | 仍后 |

## 6. 待拍板 · 第一刀范围

| 选项 | 选它得到 | 代价 / 不做 | 风险 |
|------|----------|-------------|------|
| **A ★推荐** | 仅 **StepOver 真接**：闸上步过 + 二次停住刷快照；壳钮去骨架 | 不做断点 UI / StepInto / Init；软暂停上步过诚实拒 | 软停场景用户可能懵（文案须写清） |
| B | StepOver + 最小断点（反汇行下断/列表）同刀 | 实现面大；半残风险升 | 双轨抢带宽，易两头不净 |
| C | 先断点 UI，StepOver 后刀 | 步过继续空 | 运行控制缺口仍在；与「按推荐 StepOver」相悖 |

**★理由**：A 比 B **少踩**半残双能力；比 C **多得到**用户已看见的「步过」钮从假变真（点名 S1）。

## 7. 验收（拍板后执行时）

| 过 | 不过 |
|----|------|
| Paused 点步过 → CIP 变且反汇刷新 | 仍只日志 |
| 在 CALL 上步过 → 停在返回后下一条（或诚实失败） | 步入函数深处却当成功 |
| 软暂停点步过 → 明确拒绝文案 | 静默无效果或崩 |
| UI 不卡死 | UI 线程调 StepOver/DebugLoop |
| Release 编过 | 半残钮 |

## 8. 待办

| 顺序 | 项 |
|------|-----|
| 0–2 | 磨合 + ★A 确认 + 码 → **done** |
| 3 | 手测 → **OK**（2026-12-12） |
| — | **仍可见**：断点 UI · Init · StepInto · 软暂停步过 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D53 开磨：现况 S1–S6；★A=仅 StepOver 真接 |
| 2026-12-12 | ★A 开搞：`enterStopGate` / `StepOver` 回调 / 壳去骨架 |
| 2026-12-12 | 手测 OK |
