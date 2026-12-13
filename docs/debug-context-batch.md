# NovusLab · D67 停住上下文（模块 / 线程 / 调用栈 · **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** Modules/Threads/CallStack 完整视图。须召回对照。  
> **父**：D50/D64 · N-09/N-11/N-13 · [line-L-debug.md](line-L-debug.md) · [doc-writing-rules.md](doc-writing-rules.md)  
> **已拍**：用户「测试通过」（2026-12-13）。

## 对照表（D34§8 / 文档规则§4）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A 模块** | 【NovusDbg】 | N-09；`EnumProcessModules`/`GetModuleFileNameEx`（【自有】枚举，非拷 Novus 模块库） | **复刻子集** | 符号树、节区、重定位、模块断点 UI |
| **B 线程** | 【NovusDbg】 | N-11；`CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD)` | **复刻子集** | 切换当前线程、每线程寄存器、挂起/恢复 |
| **C 调用栈** | 【NovusDbg】 | N-13；对照 `stackinfo.cpp`/`SafeStackWalk64`；本刀 dbghelp `StackWalk64` | **复刻子集** | 怀疑栈、缓存、双击跟进反汇、完整 GUI |

## 交付

| 项 | 入口 |
|----|------|
| **A** | 左侧「模块」：闸停刷新 `base +size path` |
| **B** | 左侧「线程」：TID；`*`=当前 |
| **C** | 「Call Stack」对话框 |

## 验收

| 过 | 不过 |
|----|------|
| 停住后模块非占位且含主模块 | 仍「附加后列出」 |
| 线程列表有当前 TID 带 `*` | 空/错 pid |
| Call Stack ≥1 帧（址） | 永远空且无诚实错误 |

**手测**：2026-12-13 **OK**

## 不做（仍可见 · 召回用）

Memory map · Dump · 切换线程 · 完整符号浏览器 · 多级指针 · 全量 Trace

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | ★A+B+C 开搞编通；待手测 |
| 2026-12-13 | **手测 OK**；对照表收口 |
