# NovusLab · D68 Memory map + Dump（★A+B · **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** 完整 Memory map / Dump 视图。须召回对照。  
> **父**：D67 · N-08/N-16 · [doc-writing-rules.md](doc-writing-rules.md)  
> **已拍**：用户「测试通过」（2026-12-13）。

## 对照表（文档规则§4）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A Map** | 【NovusDbg】 | N-08；`VirtualQueryEx` 枚举 | **复刻子集** | 区过滤、右键跟随、节名、可编辑属性 |
| **B Dump** | 【NovusDbg】 | N-16；Titan `MemoryReadSafe` hex 窗 | **复刻子集** | 多类型 Dump、跟随寄存器、写回、多窗 |

## 交付

| 项 | 入口 |
|----|------|
| **A** | 「Memory Map」对话框 |
| **B** | 「Dump」对话框（默 CIP） |

**手测**：2026-12-13 **OK**

## 不做（仍可见 · 召回用）

地址表多宽度 · AOB · 模糊扫 · 写 Dump · 完整 MemoryBrowser（FL F-08）

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | ★A+B 开搞编通；待手测 |
| 2026-12-13 | **手测 OK** |
