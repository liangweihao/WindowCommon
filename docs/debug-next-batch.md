# NovusLab · D64 同批 A–F（**手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** NovusDbg 模块/符号/Graph/Source 产品面已齐。  
> **主题**：薄 mod + Reserve + 条件帮助 + HW/Mem 条件 + 导出原子 + Graph/Source 真接。  
> **已拍**：用户「A到F 全搞」→ **手测 OK**（2026-12-13）。

## 对照表（D34§8）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A mod.*** | 【NovusDbg】 | `expressionfunctions` / `mod.*` 族；Lab `novus_expr` | **复刻子集**（main/base/size/fromname） | 全量 exprfunc、插件注册函数 |
| **B Reserve** | 【NovusDbg】 | `InitDLLDebugW(ReserveModuleBase, …)` Titan | **复刻子集**（UI 勾选接通） | 完整 DLL 调试选项面 |
| **C 条件帮助** | 【自有】 | P-cond-help 薄窗 | **有意差异**（文档窗，非宿主帮助系统） | Novus 助记符/表达式完整帮助 |
| **D 条件扩到 HW/Mem** | 【NovusDbg】 | SoftBP `breakCondition` 语义扩到 HW/Mem | **复刻子集** + **有意差异**（壳统一条件钮） | 日志/命令条件断点 |
| **E 导出原子** | 【NovusDbg】 | 导出名/`module.api` 解析 | **复刻子集** | 全符号/PDB 名表 |
| **F Graph/Source** | 【NovusDbg】 | N-30 Graph · N-10 Source；Zydis 草图 + dbghelp 行号 | **复刻子集**（草图/行号提示，非完整视图） | 完整 CFG 编辑器、源码浏览/断点联动 |

## 交付

| 项 | 内容 |
|----|------|
| **A** | `mod.main` / `mod.base` / `mod.size` / `mod.fromname` |
| **B** | DLL Init「ReserveModuleBase」勾选 |
| **C** | 「条件语法帮助」薄窗 |
| **D** | Soft/HW/Mem 均可设 breakCondition |
| **E** | `kernel32.GetProcAddress` / `ntdll!NtClose` 导出解析 |
| **F** | Graph=CIP 控制流草图；Source=dbghelp 行号（无 PDB 诚实） |

**仍可见（召回）**：全量 Novus exprfunc/插件；完整 Trace/Path；完整 CFG/Source 编辑器。

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | A–F 开搞编通 |
| 2026-12-13 | **手测 OK**；补对照表 |
