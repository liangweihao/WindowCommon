# NovusLab · D74 线程挂起/恢复 + 列表 CIP（★A+B · **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** 完整 Threads 控制面。须召回对照。  
> **父**：D72 · N-11 · [line-L-debug.md](line-L-debug.md) · [doc-writing-rules.md](doc-writing-rules.md)  
> **已拍**：用户「测试完成」（2026-12-13）。

## 对照表（文档规则§4）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A 挂起/恢复** | 【NovusDbg】 | N-11；`SuspendThread`/`ResumeThread`；拒挂 engine TID | **复刻子集** | 批量、优先级、完整菜单 |
| **B 列表 CIP** | 【NovusDbg】 | Threads CIP 列；`GetThreadContext` | **复刻子集** | 调用栈预览、状态图标 |

## 交付

| 项 | 入口 |
|----|------|
| **A** | 「挂起线程」「恢复线程」对选中 TID |
| **B** | 线程列表 `TID=…  CIP=0x…` |

**手测**：2026-12-13 **OK**

## 不做（仍可见 · 召回用）

AA（Auto Assembler）· Between · 模糊字符串 · 真.CT · 分组树 · 浮点扫

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | ★A+B 开搞编通；待手测 |
| 2026-12-13 | **手测 OK** |
