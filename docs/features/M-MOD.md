# M-MOD · 模块与 LDR

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

模块列表、PEB LDR、导出

## 附件 / FB 文档

- [fb-modules-ldr.md](fb-modules-ldr.md)
- [fb-module-strings.md](fb-module-strings.md)
- [fb-utf16-strings.md](fb-utf16-strings.md)

## 交叉引用

- M-SYM（符号树）
- M-MEM（映像区间）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W2-241 | LDR | PEB真读 |
| W2-242 | LDR | 对照EnumModules |
| W2-243 | LDR | 双击基址 |
| W2-244 | LDR | 路径列 |
| W2-245 | LDR | 大小列 |
| W2-246 | LDR | 刷新 |
| W2-247 | LDR | 错误提示 |
| W2-248 | LDR | Wow64需求 |
| W2-251 | LDR | PEB真读（去重并入） |
| W2-252 | LDR | 对照EnumModules（去重并入） |
| W2-253 | LDR | 双击基址（去重并入） |
| W2-257 | LDR | 错误提示（去重并入） |
| W2-258 | LDR | Wow64需求（去重并入） |
| W2-259 | LDR | 导出需求（去重并入） |
| W2-260 | LDR | 复制需求（去重并入） |
| R-161 | LDR | PEB LDR 真读 |
| R-162 | LDR | 与 EnumModules 对照 |
| R-163 | LDR | 双击跳转 |
| R-164 | LDR | 路径列 |
| R-165 | LDR | 大小列 |
| R-166 | LDR | 刷新 |
| R-167 | LDR | 导出 |
| R-168 | LDR | 复制 |
| R-169 | LDR | 缺失告警（⚠ Enum有LDR无 / LDR有Enum无） |
| R-170 | LDR | Wow64 差异（首行 Wow64=yes/no） |
| R-391 | STR | 常驻字符串面板 |
| R-392 | STR | 枚举 tip 模块 ASCII（`buildStringRows`） |
| R-393 | STR | 双击跟串址 |
| R-394 | STR | 刷新 |
| R-395 | STR | 子串过滤 |
| R-396 | STR | 复制面板 |
| R-397 | STR | 导出 txt |
| R-398 | STR | 失败/未找到/未调试/断开明文 |
| R-411 | U16 | 常驻 UTF-16 面板 |
| R-412 | U16 | `buildUtf16StringRows` |
| R-413 | U16 | 双击跟串址 |
| R-414 | U16 | 刷新 |
| R-415 | U16 | 子串过滤 |
| R-416 | U16 | 复制 |
| R-417 | U16 | 导出 |
| R-418 | U16 | 失败/未调试/断开明文 |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 本批：`setupLdrPanel`（过滤/刷新/复制/导出）· LDR↔Enum 对照与缺失告警 · Wow64 首行。模块列表过滤/复制/导出此前已有。细节见 [fb-modules-ldr.md](fb-modules-ldr.md)。
- 2026-12-15 N-19 子集：模块 ASCII 常驻；见 [fb-module-strings.md](fb-module-strings.md)。
- 2026-12-15 N-19 UTF-16 常驻；见 [fb-utf16-strings.md](fb-utf16-strings.md)。

### 已交付 · 本批加厚（编通待手测）

| ID | 域 | 要点 |
|----|----|------|
| R-871 | MOD | 模块行「Dump 基址」→ MapDump 工作台 |
| R-872 | MOD | 未调试/无基址诚实拒 |
| R-873 | MOD | 与双击跟反汇不打架（可右键/旁钮） |
| R-874 | MOD | LDR 行亦可 Dump 基址（同入口） |
| R-875 | MOD | 跳转后 hex 刷新 |
| R-876 | MOD | 过滤后仍可对可见行操作 |
| R-877 | MOD | 本刀不做完整模块浏览器 |
| R-878 | MOD | 加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |

- 2026-12-15 **编通待手测**：模块/LDR Dump 基址 R-871～878。

| ID | 域 | 要点 |
|----|----|------|
| R-1001 | MOD | 模块列表导出记住上次路径（QSettings） |
| R-1002 | MOD | LDR 导出分键记路径 |
| R-1003 | MOD | 空路径回落默认文件名 |
| R-1004 | MOD | 失败不写坏路径 |
| R-1005 | MOD | 与串导出键不打架 |
| R-1006 | MOD | 复制不回归 |
| R-1007 | MOD | 本刀不做完整模块浏览器 |
| R-1008 | MOD | 加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| R-1031 | STR | ASCII 串导出 `stringsExport/lastPath` |
| R-1032 | STR | UTF-16 导出 `utf16Export/lastPath` |
| R-1033 | STR | 空路径回落默认文件名 |
| R-1034 | STR | 失败不写坏路径 |
| R-1035 | STR | 与 modules/ldr 键不打架 |
| R-1036 | STR | 复制仍跟可见行 |
| R-1037 | STR | 本刀不做全进程扫 |
| R-1038 | STR | 加厚 [fb-module-strings.md](fb-module-strings.md) / [fb-utf16-strings.md](fb-utf16-strings.md) |

- 2026-12-15 **编通待手测**：模块/LDR 导出路径 R-1001～1008 · 串导出路径 R-1031～1038。
- 2026-12-17 **手测 OK**：G-T4-MOD（随 G-T4-WALK）。

| ID | 域 | 要点 |
|----|----|------|
| G-T4-MOD | T4 | 【NovusDbg】停住后，模块列表选中包含当前指令的那一条。这一条被过滤挡住时写「模块列表把这一条挡住了」，不选别的行。当前指令不在已枚举的模块里，不选中。双击、复制模块路径、Dump基址不改。手测 OK（随 G-T4-WALK · 2026-12-17）。仍欠：完整模块浏览器、Wow64 双视图。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |

## 待办

（空）

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。

```mermaid
flowchart LR
  A[刷新LDR] --> B[PEB InLoadOrder]
  B --> C[对照Enum]
  C --> D[缺失⚠]
  B --> E[过滤/复制/导出]
  E --> F[双击跟基址]
```
