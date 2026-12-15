# FB-Source · 源提示（N-10 子集）

> **状态**：**手测通过**（L1 · 2026-12-14）。  
> **拍板**：PDB 行号提示 + **跟到 CIP**；无 PDB 诚实说明仍可跟 CIP。不做完整源码浏览。

## 完成定义

| ID | 现象 |
|----|------|
| S1 | Source → 见行号或「无 PDB」诚实文案 + CIP |
| S2 | 点「跟到 CIP」→ 反汇跟当前 CIP |

```mermaid
flowchart LR
  A[Source] --> B[提示文]
  B --> C[跟到CIP]
```

## 手测

1. 停住 → Source  
2. 有/无 PDB 都能读懂文案  
3. 「跟到 CIP」→ 反汇正确  
