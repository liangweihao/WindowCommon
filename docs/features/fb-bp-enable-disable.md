# FB-BP · Soft 启用/禁用选中（N-27）

> **宿主对照**：【NovusDbg】断点启用/禁用。关系=复刻子集。仍欠宿主=分组树；条件红字 → 开搞中见 [fb-bp-suite.md](fb-bp-suite.md) R-681～688。  
> **续开**：HW/Mem 启停 → [fb-bp-hw-mem-enable.md](fb-bp-hw-mem-enable.md)（R-601～R-608 open）。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】BP on/off | `setUserBreakpointEnabled` + 列表 `[禁用]` | 复刻子集 | 分组（HW/Mem 启停已开待办） |

## 改后主路径

```mermaid
flowchart LR
  A[选中 Soft] --> B[禁用]
  B --> C[DeleteBPX 留表]
  C --> D[启用]
  D --> E[SetBPX 重挂]
```

## 手测

1. 闸停下 Soft → 列表有行。  
2. 选中点「禁用选中」→ 行灰 + `[禁用]`，命中不再停。  
3. 「启用选中」→ 恢复可命中。  
4. 多选批量启停；未闸停拒。
