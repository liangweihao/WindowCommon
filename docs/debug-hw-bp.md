# NovusLab · 硬件断点（D58 · ★A **手测 OK**）

> **主题**：在 SoftBP（D54）+ 条件（D57）之后，接【NovusDbg】硬件断点族（DR0–DR3）。  
> **宿主标（D34§7）**：对齐 **【NovusDbg】** `bph` / Titan `SetHardwareBreakPoint`；**不是**【ForgeLab】。  
> **父**：D54 SoftBP · D57 条件 · N-27 · G1 · [line-L-debug.md](line-L-debug.md)  
> **已拍 ★A**：执行型 HW（`UE_HARDWARE_EXECUTE` + `SIZE_1`）；列表标 HW；删/清槽；命中闸；槽满失败 → **手测 OK**。  
> **【自有】**：用户 HW 表 + `onUserHwBpCallback` → `enterStopGate`；列表 `HW · DRn · 0xADDR`。  
> **不做（仍可见）**：写/读写 HW · size 矩阵 · memBP · HW 条件 · DLL Init · P-cond-help  

## 1. 现况（编号）

| ID | 可见/可知 | 依据 | 宿主标 |
|----|-----------|------|--------|
| S1 | SoftBP + 条件 | D54/D57 手测 OK | 【NovusDbg】 |
| S2 | 「下硬件断（执行）」按钮；列表 Soft/HW 可辨 | D58 ★A 码 | 【自有】 |
| S3 | Titan `SetHardwareBreakPoint` / `DeleteHardwareBreakPoint` / `GetUnused…` | Backend | 【NovusDbg】 |
| S4 | 槽满 →「硬件断点槽已满（最多4）」 | Backend | 【自有】 |
| S5 | P-cond-help 低优 parked | D57 §8 | 文档 |

## 2–5. 评测 / 距离 / 对照

见磨合稿；★A 已确认开搞。

## 6. 范围（★A **已确认**）

| 项 | 本刀 | 宿主标 |
|----|------|--------|
| 执行型 HW + 列表 + 删/清 + 命中闸 + 槽满 | **★A** | 【NovusDbg】Titan +【自有】闸 |
| 写断 / size / memBP / HW 条件 | **不做**（仍可见） | — |

## 7. 验收（★A **手测 OK**）

| 过 | 不过 |
|----|------|
| 下执行 HW → 跑到该址停住 | 设了不停 / 崩 |
| 列表可辨 Soft vs HW | 糊成一种 |
| 删/脱离后槽释放，可再下 | 幽灵 DR / 槽泄漏 |
| 第 5 个失败有文案 | 静默失败 |
| SoftBP + 条件回归不坏 | 回归 |

## 8. 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | 磨合 + ★A + 码 + 手测 → **done** |
| — | 写断/memBP / P-cond-help 仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D57 手测 OK；P-cond-help 低优；开磨 D58 |
| 2026-12-12 | 用户确认 ★A 开搞；执行型 HW 接线 |
| 2026-12-12 | ★A **手测 OK** |
