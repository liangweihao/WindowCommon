# FB-CPU · 寄存器 FLAGS（旁注 + 改写）（N-12）

> **大能力面**（聚合文档 · 禁再拆薄刀文）。宿主：【NovusDbg】Regs / Flags。  
> **状态**：码落地 · 编通待手测（2026-12-15）  
> **覆盖**：R-491～R-498 位旁注 · R-651～R-658 改 FLAGS  
> **相关同面**：段寄存器 → [fb-seg-regs-annotate.md](fb-seg-regs-annotate.md)；变化黄底 → [fb-regs-change-highlight.md](fb-regs-change-highlight.md)（宜择机并入本面，勿再新开）  
> **新能力？** 否（加厚）

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】Flags | `buildRegs` 旁注 + `setFlagBit` 置/清 | 复刻子集 | 改段选择子、完整 Flags 编辑器 |

## 改后主路径

```mermaid
flowchart LR
  A[停住] --> B[RFLAGS 值+CF..OF 旁注]
  B --> C[改 FLAGS 菜单]
  C --> D[置/清位写回]
  D --> E[刷新旁注可叠黄底]
```

## 手测

1. 闸停后见 `RFLAGS`/`EFLAGS` 与 `CF=… ZF=…`。  
2. 「改 FLAGS」置 ZF → 旁注同步；未闸停拒。  
3. 复制/导出含 FLAGS 行。本刀不改段选择子。
