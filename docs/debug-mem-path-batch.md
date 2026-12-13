# NovusLab · D87 mem.* 读 + 薄 Path（Lab Trace）（★A+B · **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** `.trace64` / ticnd 全集 / CUDA。须召回对照。  
> **父**：D82/D86 · W-02/I4 · N-05 · [doc-writing-rules.md](doc-writing-rules.md)  
> **已拍**：用户「测试完成」（2026-12-13）。

## 对照表（文档规则§4）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A mem.*** | 【NovusDbg】 | exprfunc / 内存原子 | **复刻子集** | 字符串读、写内存函数 |
| **B 薄 Path** | 【自有】W-02 + 【NovusDbg】Trace 野心 | `wc_path_*`；Lab `setTraceRecording` | **有意差异**（文本 Trace 落盘，非 `.trace64`；D87 灌步须手；**D95** 加厚 ticnd 薄自动） | 真 Run Trace、完整脚本灌、Trace 视图 Open |

## 交付

| 项 | 入口 |
|----|------|
| **A** | 条件：`mem.byte/word/dword/qword(addr)` |
| **B** | W · Path 追踪 → 开录/停（映射 Lab Trace） |

**手测**：2026-12-13 **OK**

## 不做（仍可见 · 召回用）

真 `.trace64` · ticnd 自动灌 · CUDA · 汇编码 AA · `{$}`

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | ★A+B 开搞 |
| 2026-12-13 | 接线+编通；待手测 |
| 2026-12-13 | **手测 OK** |
