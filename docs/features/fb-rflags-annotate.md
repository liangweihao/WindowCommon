# FB-CPU · RFLAGS 位旁注（N-12）

> **宿主对照**：【NovusDbg】寄存器 Flags。关系=复刻子集。仍欠宿主=段寄存器面板/改 Flags。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】Flags | `buildRegs` / `formatRegsFromContext` | 复刻子集 | 段寄存器、Flags 就地改写 |

## 改后主路径

```mermaid
flowchart LR
  A[停住] --> B[寄存器面板]
  B --> C[RFLAGS值]
  C --> D[CF..OF 位旁注]
```

## 手测

1. 闸停后寄存器区见 `RFLAGS`/`EFLAGS` 十六进制。  
2. 下一行见 `CF=… ZF=…` 等位。  
3. 复制/导出寄存器含 FLAGS 行。
