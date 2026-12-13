# NovusLab · 内存断点（D60 · ★A **手测 OK**）

> **主题**：【NovusDbg】**内存写断**（`SetMemoryBPXEx` / `UE_MEMORY_WRITE`）。  
> **宿主标（D34§7）**：对齐 Titan memBP；**不是**【ForgeLab】。  
> **父**：D54–D59 · N-27 · G1  
> **已拍 ★A**：基址+长度对话框；列表 `Mem-W`；RestoreOnHit；命中「内存断停住」；删/脱离 `RemoveMemoryBPX` → **手测 OK**。  
> **不做（仍可见）**：READ/EXECUTE mem（→D62）· HW size · Reserve · P-cond-help  

## 验收（★A **手测 OK**）

| 过 | 不过 |
|----|------|
| 「下内存断」基址+长度 → 列表 `Mem-W · 0x… · len=` | 设失败无文案 |
| 区内写入 → 闸停「内存断停住」 | 写了不停 / 崩 |
| 删/脱离清；Soft/HW 回归 | 幽灵页保护 |

## 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | 磨合 + ★A + 码 + 手测 → **done** |
| — | READ/EXE mem 仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 开磨；用户「按推荐」★A |
| 2026-12-12 | 开搞；编通待手测 |
| 2026-12-12 | ★A **手测 OK** |
