# NovusLab · D82 薄 exprfunc 加厚 + Trace 寄存器（★A+B · **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** 全量 exprfunc / 完整 Trace。须召回对照。  
> **父**：D57/D64/D66 · N-05/N-28 · [doc-writing-rules.md](doc-writing-rules.md)  
> **已拍**：用户「测试通过」（2026-12-13）。

## 对照表（文档规则§4）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A exprfunc** | 【NovusDbg】 | `expressionfunctions` 位运算/`mem.valid` | **复刻子集** | 全量插件函数、dis.* 深集 |
| **B Trace regs** | 【NovusDbg】 | N-28 追踪采集 | **复刻子集** | 连续指令 Trace、回放/Path、采集面板 |

## 交付

| 项 | 入口 |
|----|------|
| **A** | 条件：`bswap` / `hibyte`… / `mem.valid` |
| **B** | Trace 行含 `rax=` `rsp=` |

**手测**：2026-12-13 **OK**

## 不做（仍可见 · 召回用）

全量 exprfunc · 完整 Trace/Path · AA · 正则 · 4+ 指针

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | ★A+B 开搞 |
| 2026-12-13 | 接线+编通；待手测 |
| 2026-12-13 | **手测 OK** |
