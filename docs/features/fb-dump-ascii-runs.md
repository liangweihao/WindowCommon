# FB-Dump · ASCII 串旁注（N-16）

> **宿主对照**：【NovusDbg】Dump 可读串。关系=复刻子集。仍欠宿主=完整编辑器。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】Dump | `buildMemoryDump(..., withAsciiRuns)` | 复刻子集 | 多类型编辑、跟寄存器多窗 |

## 改后主路径

```mermaid
flowchart LR
  A[Dump工作台] --> B{ASCII串旁注?}
  B -->|开| C[提取≥4可打印]
  C --> D[; ascii 行]
  B -->|关| E[仅 hex|ascii列]
```

## 手测

1. 工作台勾选「ASCII 串旁注」→ 底部有 `; ascii @+…`。  
2. 取消勾选刷新 → 无串旁注段。  
3. 无串区显示「无 ≥4 可打印串」。
