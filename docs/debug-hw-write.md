# NovusLab · 写硬件断点（D59 · ★A **手测 OK**）

> **主题**：在执行型 HW（D58）上加【NovusDbg】**写断**（`UE_HARDWARE_WRITE`）。  
> **宿主标（D34§7）**：对齐 **【NovusDbg】** Titan `SetHardwareBreakPoint` WRITE；**不是**【ForgeLab】。  
> **父**：D58 ★A · N-27 · G1 · [debug-hw-bp.md](debug-hw-bp.md)  
> **已拍 ★A**：`WRITE`+`SIZE_1`；列表 `HW-W`；手输地址；共 4 槽；命中「写断停住」→ **手测 OK**。  
> **不做（仍可见）**：size 矩阵 · READWRITE · memBP · DLL Init · P-cond-help  

## 验收（★A **手测 OK**）

| 过 | 不过 |
|----|------|
| 「下写断」输入可写址 → 列表 `HW-W · DRn · 0x…` | 设失败无文案 |
| 目标写入该址 → 闸停「写断停住」 | 写了不停 |
| 与执行型共槽；满 4 失败 | 静默 |
| Soft/条件/执行 HW 回归 | 回归 |

## 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | 磨合 + ★A + 码 + 手测 → **done** |
| — | size/RW/memBP 仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 开磨；用户确认 ★A 开搞 |
| 2026-12-12 | 码：`setUserHardwareWriteBreakpoint` + UI；编通待手测 |
| 2026-12-12 | ★A **手测 OK** |
