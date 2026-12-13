# NovusLab · StepInto 步入（D56 · ★A **手测 OK**）

> **主题**：运行控制补「步入」，与已有【NovusDbg】StepOver 对称。  
> **宿主标（D34§7）**：对齐 **【NovusDbg】** Titan `StepInto`；**不是**【ForgeLab】扫表。  
> **已拍 ★A**：镜像 D53——闸 `StepInto` + 工具栏「步入」+ 软暂停拒。  
> **父**：D53 StepOver 手测 OK · G1 · [debug-step-over.md](debug-step-over.md) · [line-L-debug.md](line-L-debug.md)  
> **取自【NovusDbg】**：`StepInto(TITANCBSTEP)`（Titan；CALL 进函数；对照 `cbDebugStepInto` 族）。  
> **【自有】**：复用 `enterStopGate` / 闸动作；壳工具栏「步入」。  
> **不做（仍可见）**：条件/HW 断点 · DLL Init · Source/Graph · D28 · 软暂停上步入 · F7/F8

## 1. 现况（编号）

| ID | 可见/可知 | 依据 | 宿主标 |
|----|-----------|------|--------|
| S1 | 「步过」闸上真接；软暂停拒绝 | D53 | 【NovusDbg】`StepOver` |
| S2 | 工具栏无「步入」 | `MainWindow` 仅 `actStep_` | 【自有】 |
| S3 | Titan 已链 `StepInto` | `TitanEngine.h` | 【NovusDbg】 |
| S4 | 闸动作仅 Continue / StepOver / Detach / Stop | `GateAction` | 【自有】 |
| S5 | 条件断点 / D16 仍挂 | 账本 | 各线 |

## 2. 评测

| ID | 评 | 为何 |
|----|----|------|
| S1 | 可接受 | 步过已验，可镜像步入 |
| S2 | 不可接受（本轮目标） | 运行控制三角缺一角 |
| S3 | 可接受 | 核能力在 |
| S4 | 别扭 | 缺 `StepInto` 闸动作 |
| S5 | 可接受 | 本轮不磨 |

## 3. 距离

缺的是：**Paused 闸上 → Titan StepInto →「步入停住」再刷快照**；壳多一钮。  
不是缺引擎符号。

## 4. 现在 / 优化后

**现在**：能继续、能步过；CALL 上只能跨过，不能进函数。

**优化后**：停住点「步入」→ 进 CALL（或普通指令单步）→ 再停住刷反汇；软暂停诚实拒绝（同 D53）。

### 流程说明（改后）

```text
调试已停在闸上（Paused）
  → 点「步入」
  → 工人：闸动作 StepInto → Titan::StepInto(cb)
  → 命中 → enterStopGate（「步入停住」）
  → 可继续 / 步过 / 再步入 / 脱离 / 停止
分叉：
  · 软暂停 / 非闸 → 问题态（同步过）
  · 未调试 → 拒绝
```

## 5. 邻域一瞥

| 未磨的面 | 不管会怎样 | 建议 |
|----------|------------|------|
| 【NovusDbg】条件断点 | 只能 SoftBP/步 | 仍后 |
| D16 扫中切 A | 未专项验 | 可并行手测 |
| DLL Init | 打开 dll 仍拒 | 仍后 |
| 快捷键 F7/F8 | 仅鼠标钮 | 可后加厚 |

## 6. 范围（★A **已确认**）

| 项 | 约定 | 宿主标 |
|----|------|--------|
| `GateAction::StepInto` + Titan `StepInto` + 工具栏「步入」+ 软暂停拒 | **★A 本刀** | 【NovusDbg】+【自有】闸 |
| F7/F8 · 条件断点 · 软暂停步入 | **不做**（仍可见） | — |

## 7. 验收（拍板后）

| 过 | 不过 |
|----|------|
| Paused 点步入 → CIP 变且反汇刷新 | 无钮或只日志 |
| CALL 上步入 → 停在函数内（或诚实失败） | 表现成步过 |
| 软暂停点步入 → 拒绝文案 | 静默/崩 |
| UI 不卡死 | UI 线程调 StepInto/DebugLoop |

## 8. 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | 磨合 + 开搞 + 手测 → **OK** |
| — | 条件断点 / D16 仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D56 开磨：【NovusDbg】StepInto；★A=镜像 D53 |
| 2026-12-12 | 用户「按推荐」确认 ★A |
| 2026-12-12 | 开搞：GateAction::StepInto + 工具栏步入 |
| 2026-12-12 | 手测 OK |
