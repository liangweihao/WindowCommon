# NovusLab 调试技巧卡

程序入口：**帮助 → 调试技巧…**（或 **视图 → 帮助 → 调试技巧…**）

## 怎么更新（不必重编）

读取顺序（先命中先用）：

1. `QSettings` 键 `tips/overridePath`（绝对路径）
2. `%AppData%\WindowCommon\NovusLab\tips\debug_tips.json`
3. 程序目录旁 `tips\debug_tips.json`
4. 内置资源 `:/tips/debug_tips.json`（本目录随安装包）

改 JSON 后重新打开「调试技巧」即可。

## 字段

| 字段 | 含义 |
|------|------|
| `id` | 稳定码，便于以后按场景推送 |
| `title` | 列表标题 |
| `tags` | **相关主题**（chips 可点过滤；列表也会拼展示） |
| `what` / `when` / `how` | 做什么 · 什么时候 · 怎么用 |
| `action` | 一键动作 id（可空 → 按钮不可点） |
| `actionLabel` | 按钮文案 |

一键按钮是否可点由 `MainWindow::canRunDebugTipAction` 按现场判定（未调试 / 未选反汇行等）；不可点时 tooltip 写原因。UI 走 **coder_night** 禁用态。

### 已接动作

| action | 效果 | 可点条件（摘要） |
|--------|------|------------------|
| `open_seh` | 打开 SEH 工作台 | 已调试闸停 |
| `open_graph` | 打开控制流图 | 已调试闸停 |
| `open_pseudocode` | 打开伪代码窗 | 已调试闸停 |
| `open_cond_help` | 条件语法帮助 | 始终 |
| `assemble_here` | 迷你汇编 | 已调试闸停 |
| `soft_bp_here` | 当前反汇行 Soft 断 | 已调试 + 选中有址反汇行 |

新动作在 `canRunDebugTipAction` / `runDebugTipAction` 加分支即可。

## 和效率功能的关系

技巧卡是 **可更新说明书 + 一键入口**；真正省事的能力仍落在程序动作上（SEH 下断、控制流跟块、双击跟跳等）。以后可按 `tags` / 闸停原因自动推一张卡（例如异常停推 `seh-on-exception`）。
