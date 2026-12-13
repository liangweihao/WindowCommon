# NovusLab · 内存读/执行断（D62 · ★A **手测 OK**）

> **主题**：【NovusDbg】**Mem-R / Mem-X**（`SetMemoryBPXEx` READ/EXECUTE）；同刀保留 Mem-W。  
> **宿主标（D34§7）**：对齐 Titan memBP；**不是**【ForgeLab】。  
> **父**：D60 · N-27 · G1 · [debug-mem-bp.md](debug-mem-bp.md)  
> **已拍 ★A（+同批 Mem-X）** → **手测 OK**（2026-12-13）。  
> **不做（仍可见）**：Reserve · 符号 · P-cond-help  

## 验收（★A **手测 OK**）

| 过 | 不过 |
|----|------|
| 下 Mem-R / Mem-X → 列表可辨 | 仍只能 Mem-W |
| 读/执行命中 → 分型闸停 | 不停 / 崩 |
| 删/脱离清；Mem-W 回归 | 幽灵页保护 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | 开磨 ★A=Mem-R；同批 Mem-X / HW size |
| 2026-12-13 | 码编通；**手测 OK** |
