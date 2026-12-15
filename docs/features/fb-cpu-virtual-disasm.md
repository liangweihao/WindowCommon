# FB-CPU · 虚拟滚动反汇（N-04 / N-29）

> **功能块**（非 Dn 微切片）。宿主：【NovusDbg】CPU 反汇主视图。  
> **状态**：**手测通过**（主路径 + ←→ 跟跳加厚 · 2026-12-14）。  
> **续开已收**：内置汇编写回子集见 [fb-cpu-assemble-writeback.md](fb-cpu-assemble-writeback.md)（R-351～R-358 · 2026-12-15）。

## 对照

| | NovusDbg | NovusLab 本块 |
|--|----------|----------------|
| 呈现 | 虚拟列表，滚到哪解到哪 | `QListWidget` + 近底/近顶续解 |
| 初始 | 一屏指令 | 停住/跳转后一窗（后端按页解） |
| 跟跳栈 / 侧栏箭头 | 有 | **← → + 顶栏调试菜单**（视图跳转历史；真停住清栈） |
| Soft 双击下断 | 有 | 保留 |
| CIP 行高亮 | 有 | 停住/跳转后按 regs `RIP` 匹配加粗绿底 |

## 改后主路径（F2 · 含跟跳）

```mermaid
flowchart LR
  A[停住] --> B[反汇列表]
  B --> C[跳转或回 CIP]
  C --> B
  B --> D[点左箭头]
  D --> E[回到上一窗]
  E --> F[点右箭头]
  F --> C
```

仍欠：交叉引用面板 / 完整跟跳栈 GUI。CIP ▶ + 行级跟跳加厚见 [fb-cip-highlight.md](fb-cip-highlight.md)（同面勿再拆微文）。

## 完成定义（手测 · 加厚）

1. 停住后反汇上方可见 **← →**（跟跳）。  
2. 「反汇跳转…」换窗后 **←** 可亮；点 ← 回到上一窗。  
3. 再点 **→** 可前进到刚离开的窗。  
4. 再次真停住（或重新进调试停住）后栈清空，← 灰。  
5. 原 FB-CPU 主路径（滚续解 / CIP 高亮 / SoftBP）不回归。

## 代码落点

| 层 | 路径 |
|----|------|
| 跟跳栈 | `DebugModePage` `disasmNavHistory_` / `navigateDisasmHistory` |
| 跳转不洗栈 | `applyDisasmView`；真停住 `setStoppedSnapshot` 清栈 |
| 接线 | `MainWindow` goto/return → `applyDisasmView` |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | 功能块开搞；CIP 行高亮 |
| 2026-12-14 | 主路径手测通过 |
| 2026-12-14 | 加厚：←→ 跟跳栈；applyDisasmView；编通待手测 |
| 2026-12-14 | 用户口令：手测通过（FB-CPU 加厚 ←→） |
| 2026-12-15 | 旁注加厚：性能帽 / CIP 优先 / call·jmp·jcc 目标符号；buildDisasm 接入（待统一编译） |
