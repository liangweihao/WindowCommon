# M-META · 任务元层 / 壳态

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

进度硬闸、UI 壳、跨模块对齐、文档规程

## 附件 / FB 文档

- [fb-meta-shell.md](fb-meta-shell.md)
- [fb-notes.md](fb-notes.md)
- [fb-bookmarks-labels.md](fb-bookmarks-labels.md)
- [fb-recent-gotos.md](fb-cpu-virtual-disasm.md)
- [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md)
- [fb-anno-session-json.md](fb-bookmarks-labels.md)
- [INDEX.md](INDEX.md)

## 交叉引用

- 全部模块

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W2-171 | UI | 灰显未调试 |
| W2-162 | UI | 刷新TEB |
| W2-163 | UI | 刷新句柄 |
| W2-164 | UI | Trace按钮行 |
| W2-165 | UI | 左栏布局 |
| W2-166 | UI | 双击断点 |
| W2-167 | UI | 双击LDR |
| W2-168 | UI | 双击符号 |
| W2-169 | UI | 问题态一行 |
| W2-170 | UI | 日志结论 |
| W2-341 | REQ | 账本编号 |
| W2-332 | REQ | 状态列 |
| W3-333 | REQ | 召回口令 |
| W4-334 | REQ | 越过手测 |
| W4-335 | REQ | 越过编译 |
| W2-336 | REQ | 硬闸停桩 |
| W2-337 | REQ | wave对齐 |
| W3-338 | REQ | 进度同步 |
| W4-339 | REQ | feature-blocks |
| W2-340 | REQ | 禁止push |
| W3-291 | UI | PDB行编辑 |
| W3-292 | UI | Source面板 |
| W3-283 | UI | 栈槽面板 |
| W3-284 | UI | 按钮行 |
| W3-285 | UI | 布局伸缩 |
| W4-307 | UI | 双击 |
| W4-305 | UI | 标签 |
| W3-288 | UI | 占位文案 |
| W4-309 | UI | 灰显 |
| W4-310 | UI | 对齐 |
| W3-341 | REQ | W3编号 |
| W4-342 | REQ | done/open |
| W3-336 | REQ | 停桩闸 |
| W3-337 | REQ | 承接W2 |
| W4-340 | REQ | 禁push |
| W4-311 | UI | 调用栈面板 |
| W4-312 | UI | 内存图面板 |
| W4-303 | UI | 特权面板 |
| W4-304 | UI | 按钮 |
| W4-306 | UI | 布局 |
| W4-308 | UI | 占位 |
| W4-341 | REQ | W4编号 |
| W4-333 | REQ | 召回 |
| W4-336 | REQ | 停桩 |
| W4-337 | REQ | 承接W3 |
| W4-338 | REQ | 进度 |
| W2-172 | UI | 刷新TEB（去重并入） |
| W2-173 | UI | 刷新句柄（去重并入） |
| W2-174 | UI | Trace按钮行（去重并入） |
| W2-175 | UI | 左栏布局（去重并入） |
| W2-176 | UI | 双击断点（去重并入） |
| W2-177 | UI | 双击LDR（去重并入） |
| W2-178 | UI | 双击符号（去重并入） |
| W2-179 | UI | 问题态一行（去重并入） |
| W2-180 | UI | 日志结论（去重并入） |
| W2-342 | REQ | 状态列（去重并入） |
| W3-343 | REQ | 召回口令（去重并入） |
| W4-344 | REQ | 越过手测（去重并入） |
| W4-345 | REQ | 越过编译（去重并入） |
| W2-346 | REQ | 硬闸停桩（去重并入） |
| W2-347 | REQ | wave对齐（去重并入） |
| W3-348 | REQ | 进度同步（去重并入） |
| W4-349 | REQ | feature-blocks（去重并入） |
| W2-350 | REQ | 禁止push（去重并入） |
| W3-293 | UI | 栈槽面板（去重并入） |
| W3-294 | UI | 按钮行（去重并入） |
| W3-295 | UI | 布局伸缩（去重并入） |
| W4-317 | UI | 双击（去重并入） |
| W4-315 | UI | 标签（去重并入） |
| W3-298 | UI | 占位文案（去重并入） |
| W4-319 | UI | 灰显（去重并入） |
| W4-320 | UI | 对齐（去重并入） |
| W3-346 | REQ | 停桩闸（去重并入） |
| W3-347 | REQ | 承接W2（去重并入） |
| W4-350 | REQ | 禁push（去重并入） |
| W4-313 | UI | 特权面板（去重并入） |
| W4-314 | UI | 按钮（去重并入） |
| W4-316 | UI | 布局（去重并入） |
| W4-318 | UI | 占位（去重并入） |
| W4-343 | REQ | 召回（去重并入） |
| W4-346 | REQ | 停桩（去重并入） |
| W4-347 | REQ | 承接W3（去重并入） |
| W4-348 | REQ | 进度（去重并入） |
| R-326 | UX | 未调试/未闸停灰显（setPausedShellEnabled） |
| R-327 | UX | 闸上才可写（继续后禁写） |
| R-328 | UX | 错误进问题态（debugFailed→setProblem） |
| R-329 | UX | 日志一行结论（停住/继续/结束/失败） |
| R-330 | UX | 菜单与左栏一致（FB-Chrome 既有 + 面板动作） |
| R-346 | ALIGN | 断点列表↔条件编辑（闸停可写） |
| R-347 | ALIGN | 模块↔符号树（停住同刷） |
| R-348 | ALIGN | 线程↔TEB（停住同刷；切线程连刷见 M-THR） |
| R-349 | ALIGN | Trace↔模块列（停住按列开关重刷） |
| R-350 | ALIGN | LDR↔模块列表（停住同刷 + LDR 对照段） |
| R-381 | NOTE | 常驻笔记面板 |
| R-382 | NOTE | 行来自 `sessionNoteRows` |
| R-383 | NOTE | 双击跟跳 |
| R-384 | NOTE | 刷新 |
| R-385 | NOTE | 子串过滤 |
| R-386 | NOTE | 加/改当前反汇行 + 删选中 |
| R-387 | NOTE | 复制面板 |
| R-388 | NOTE | 导出 txt；空/断开占位 |
| R-401 | BM | 书签常驻面板 |
| R-402 | LB | 标签常驻面板 |
| R-403 | BM/LB | 行来自 sessionBookmark/LabelRows |
| R-404 | BM/LB | 双击跟跳 |
| R-405 | BM | 切换当前反汇行书签 |
| R-406 | LB | 标/改当前行 + 删选中标签 |
| R-407 | BM/LB | 子串过滤 + 复制 |
| R-408 | BM/LB | 导出 txt；空/断开占位 |
| R-431 | RECENT | 常驻最近跟跳面板 |
| R-432 | RECENT | `recentGotoRows` |
| R-433 | RECENT | 双击跟跳 |
| R-434 | RECENT | 刷新 |
| R-435 | RECENT | 子串过滤 |
| R-436 | RECENT | 复制 |
| R-437 | RECENT | 导出 |
| R-438 | RECENT | 空/断开占位；停住同刷 |
| R-461 | LOG | 「仅结论」勾选（行含「结论：」） |
| R-462 | LOG | 与子串过滤可叠加 |
| R-463 | LOG | 可见行数标签 |
| R-464 | LOG | 清空后计数归零 |
| R-465 | LOG | 无匹配诚实文案 |
| R-466 | LOG | 复制仍跟可见行 |
| R-467 | LOG | 导出仍跟可见行 |
| R-468 | LOG | 文档 |
| R-581 | LIB | 书签/标签旁「JSON导出」 |
| R-582 | LIB | 「JSON导入」读会话库 |
| R-583 | LIB | 复用 sessionAnnotationsToJson |
| R-584 | LIB | FromJson 分拣 notes/labels |
| R-585 | LIB | 导入后刷新书签/标签/笔记面板 |
| R-586 | LIB | 底栏结论路径 |
| R-587 | LIB | 空/坏 JSON 诚实失败 |
| R-588 | LIB | 文档 |
| R-771 | LOG | 日志「仅错误/警告」薄过滤（与「仅结论」可叠或互斥须标明） |
| R-772 | LOG | 可见行计数 |
| R-773 | LOG | 空过滤诚实 |
| R-774 | LOG | 本刀不做独立 Log 窗 |
| R-775 | LOG | 复制仍跟可见行 |
| R-776 | LOG | 开关默认关 |
| R-777 | LOG | 与清日志不打架 |
| R-778 | LOG | 加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| R-781 | LIB | JSON 导出记住上次路径（QSettings） |
| R-782 | LIB | JSON 导入记住上次路径 |
| R-783 | LIB | 空路径回落默认文件名 |
| R-784 | LIB | 失败不写坏路径 |
| R-785 | LIB | 本刀不做自动落盘 |
| R-786 | LIB | 本刀不做 Favourites |
| R-787 | LIB | 导入成功仍刷新面板 |
| R-788 | LIB | 加厚 [fb-anno-session-json.md](fb-bookmarks-labels.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 本批：`setPausedShellEnabled` · 停住全左栏对齐刷新 · 继续/结束灰显写 · 底栏「结论：」一行。细节见 [fb-meta-shell.md](fb-meta-shell.md)。  
- 2026-12-15 N-07 子集：Notes 常驻；见 [fb-notes.md](fb-notes.md)。  
- 2026-12-15 N-20 子集：书签+标签常驻；见 [fb-bookmarks-labels.md](fb-bookmarks-labels.md)。  
- 2026-12-15 最近跟跳常驻；见 [fb-recent-gotos.md](fb-cpu-virtual-disasm.md)。  
- 2026-12-15 N-06「仅结论」过滤；见 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md)。  
- 2026-12-15 N-20 会话库 JSON 进出；见 [fb-anno-session-json.md](fb-bookmarks-labels.md)。  
- 2026-12-15 **编通待手测**：仅错误/警告 R-771～778 · JSON 记住路径 R-781～788。  
- 硬闸仍有效：编译等用户通知；禁止擅自 commit/push（见 INDEX）。

### 已交付 · 本批加厚（编通待手测）

| ID | 域 | 要点 |
|----|----|------|
| R-831 | NOTE | Notes 导出记住上次路径（QSettings） |
| R-832 | NOTE | 空路径回落默认文件名 |
| R-833 | NOTE | 失败不写坏路径 |
| R-834 | NOTE | 复制仍跟可见行 |
| R-835 | NOTE | 与 JSON 会话库路径键不打架（分键） |
| R-836 | NOTE | 本刀不做跨会话自动落盘 |
| R-837 | NOTE | 导入/加删笔记不回归 |
| R-838 | NOTE | 加厚 [fb-notes.md](fb-notes.md) |

- 2026-12-15 **编通待手测**：Notes 导出记路径 R-831～838。

| ID | 域 | 要点 |
|----|----|------|
| R-901 | LIB | 书签导出记住上次路径（QSettings，分键） |
| R-902 | LIB | 标签导出记住上次路径（分键） |
| R-903 | LIB | 空路径回落默认文件名 |
| R-904 | LIB | 失败不写坏路径 |
| R-905 | LIB | 与 notes/annoJson 路径键不打架 |
| R-906 | LIB | 复制仍跟可见行 |
| R-907 | LIB | 本刀不做自动落盘 |
| R-908 | LIB | 加厚 [fb-bookmarks-labels.md](fb-bookmarks-labels.md) |

- 2026-12-15 **编通待手测**：书签/标签导出记路径 R-901～908。

| ID | 域 | 要点 |
|----|----|------|
| R-1161 | RECENT | 最近跟跳导出记住上次路径（QSettings） |
| R-1162 | RECENT | 空路径回落默认文件名 |
| R-1163 | RECENT | 失败不写坏路径 |
| R-1164 | RECENT | 导出跟可见行 |
| R-1165 | RECENT | 与 JSON/书签键不打架 |
| R-1166 | RECENT | 复制不回归 |
| R-1167 | RECENT | 本刀不做跨会话持久化 |
| R-1168 | RECENT | 加厚 [fb-recent-gotos.md](fb-cpu-virtual-disasm.md) |
| R-1171 | XREF | 入边导出记住上次路径（分键） |
| R-1172 | XREF | 出边导出记住上次路径（分键） |
| R-1173 | XREF | 空路径回落默认文件名 |
| R-1174 | XREF | 失败不写坏路径 |
| R-1175 | XREF | 与 recent 键不打架 |
| R-1176 | XREF | 复制不回归 |
| R-1177 | XREF | 本刀不做全库 xref |
| R-1178 | XREF | 加厚 [fb-xref.md](fb-xref.md) / [fb-xref-thicken.md](fb-xref.md) |

- 2026-12-15 **编通待手测**：最近跟跳导出路径 R-1161～1168 · xref 导出路径 R-1171～1178。

| ID | 域 | 要点 |
|----|----|------|
| R-1311 | LOG | 日志导出记住上次路径（`logExport`） |
| R-1312 | LOG | 空路径回落默认文件名 |
| R-1313 | LOG | 失败不写坏路径 |
| R-1314 | LOG | 文件菜单与底栏导出同键 |
| R-1315 | LOG | 与仅结论/仅错过滤不打架（导出全量可见文本） |
| R-1316 | LOG | 清日志不回归 |
| R-1317 | LOG | 本刀不做独立日志窗 |
| R-1318 | LOG | 加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |

- 2026-12-15 **编通待手测**：日志导出记路径 R-1311～1318。

| ID | 域 | 要点 |
|----|----|------|
| R-1471 | LIB | 工具「导出注解 JSON」接 `annoJson`（与面板同键） |
| R-1472 | LIB | 空路径回落默认文件名 |
| R-1473 | LIB | 失败不写坏路径 |
| R-1474 | LIB | 与面板导出不打架 |
| R-1475 | LIB | 书签/标签导出不回归 |
| R-1476 | LIB | Notes 导出不回归 |
| R-1477 | LIB | 本刀不做自动持久化 |
| R-1478 | LIB | 加厚 [fb-anno-session-json.md](fb-bookmarks-labels.md) |
| R-1481 | LIB | 工具「导入注解 JSON」接 `annoJson`（与导出同键） |
| R-1482 | LIB | 空路径允许空起步 |
| R-1483 | LIB | 失败不写坏路径 |
| R-1484 | LIB | 成功才写路径 |
| R-1485 | LIB | 与面板导入不打架 |
| R-1486 | LIB | 导入后面板刷新不回归（工具入口可后置刷） |
| R-1487 | LIB | 本刀不做合并冲突 UI |
| R-1488 | LIB | 加厚 [fb-anno-session-json.md](fb-bookmarks-labels.md) |

- 2026-12-15 **编通待手测**：工具注解 JSON 进出同键 R-1471～1488。

| ID | 域 | 要点 |
|----|----|------|
| R-1561 | SHELL | 「打开文件调试」记住上次路径（`openExe`） |
| R-1562 | SHELL | 空路径允许空起步 |
| R-1563 | SHELL | 文件存在才写路径 |
| R-1564 | SHELL | 与 Inspect `openPe` 分家 |
| R-1565 | SHELL | Init 参数对话框不回归 |
| R-1566 | SHELL | Attach 不回归 |
| R-1567 | SHELL | 本刀不做最近文件菜单 |
| R-1568 | SHELL | 加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| R-1571 | SHELL | Inspect「打开 PE」记住上次路径（`openPe`；成功才写） |
| R-1572 | SHELL | 空路径允许空起步 |
| R-1573 | SHELL | 失败不写坏路径 |
| R-1574 | SHELL | 与 `openExe` 分家 |
| R-1575 | SHELL | PE 字段查看不回归 |
| R-1576 | SHELL | 调试 Init 不回归 |
| R-1577 | SHELL | 本刀不做最近 PE 菜单 |
| R-1578 | SHELL | 加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-LOG-GO | LOG | 【NovusDbg】跟这一行：光标放在底栏日志的一行，点「跟这一行」，反汇跟到这一行里最后一处 0x 地址，并切到调试页。没有地址写「这一行没有地址」。未调试写「请先进入调试」。复制日志仍是整份可见日志。待你编译。仍欠：独立日志窗。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-NOTE-DEL | NOTE | 【NovusDbg】删笔记：选中一条笔记再点「删」，这条笔记消失。没选中，或这一行没有地址，写「请先选中笔记」。加/改、双击仍跟跳。待你编译。仍欠：持久化用户库。加厚 [fb-notes.md](fb-notes.md) |
| G-NOTE-TXT | NOTE | 【NovusDbg】复制正文：选中一条笔记，点「复制正文」，剪贴板只有正文，地址不带上。正文里可以有空格。没选中或没有地址，写「请先选中笔记」。没有正文写「这条笔记没有正文」。复制仍是整表。删、加/改、双击不改。待你编译。仍欠：持久化用户库。加厚 [fb-notes.md](fb-notes.md) |
| G-PE-SEC | PE | 【自有】检视里打开 PE：概览下面每个区段一行（名字、RVA、虚大小、文件大小）。底栏「已列出 N 个区段」。没有区段写「这个 PE 没有区段」。区段读失败仍留概览，写「概览已开，区段读不出来」。打不开文件仍是原来的失败句。进入调试时自动灌 PE 的旧日志不改。编通待手测。仍欠：跟到入口。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-PE-EXP | PE | 【自有】同一份 PE 文本在区段后面列出导出：名字 + RVA，转发导出写「转发」。底栏再写「已列出 N 个导出」。没有导出写「这个 PE 没有导出」。读失败写「导出读不出来」，区段句仍在。不跟到反汇。待你编译。仍欠：跟到入口。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-PE-IMP | PE | 【自有】导出块后面列出导入：DLL 一行，下面是函数名。没有导入写「这个 PE 没有导入」。读失败写「导入读不出来」，区段和导出句仍在。底栏「已列出 N 个导入」。不跟跳。手测 OK（2026-12-18）。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-PE-GO | PE | 【NovusDbg】检视「跟到入口」：反汇跟到模块基址+入口 RVA，并切回顶栏 **调试** Tab。文件没在进程写「这个文件没在当前进程里」。入口 0 / 未调试 / 未加载 PE 诚实失败。**校准（2026-12-21）**：须切 modeBar，不能只改 modes_。手测 OK（2026-12-18）。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-PE-BROWSER | PE | 【自有】检视 PE：基础信息表 + 区段/导出/导入分类树（导入 DLL→函数二级，DLL 名小写）+ 搜索过滤。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-PE-MAP | PE | 【自有】检视横向映像色块：区段按颜色区分用途，点块看详情+同步树；竖线标入口。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |

- 2026-12-15 **编通待手测**：打开 exe/PE 记路径 R-1561～1578。
- 2026-12-17 **待你编译**：G-LOG-GO。
- 2026-12-17 **待你编译**：G-UX-LOG-HUMAN。
- 2026-12-17 **待你编译**：G-UX-INSPECT-HOME。
- 2026-12-17 **待你编译**：G-UX-HELP-HUMAN。
- 2026-12-18 **待你编译**：G-UX-EXTRA-GAP。
- 2026-12-18 **待你编译**：G-UX-LOG-QUIET。
- 2026-12-18 **待你编译**：G-UX-DEBUG-STUBS。
- 2026-12-18 **待你编译**：G-UX-SESSION-IDLE。
- 2026-12-18 **待你编译**：G-UX-TASK-IDLE。
- 2026-12-18 **待你编译**：G-UX-CTX-HINT。
- 2026-12-18 **待你编译**：G-UX-LOG-TIP。
- 2026-12-18 **待你编译**：G-UX-VIEW-HINT。
- 2026-12-18 **待你编译**：G-UX-EXTRA-HINT。
- 2026-12-18 **待你编译**：G-UX-DIALOG-HINT。
- 2026-12-18 **待你编译**：G-UX-VIEW-ANN。
- 2026-12-18 **待你编译**：G-UX-LOG-SRC。
- 2026-12-18 **待你编译**：G-UX-PANEL-SRC。
- 2026-12-18 **待你编译**：G-UX-SESSION-WORD。
- 2026-12-18 **待你编译**：G-UX-RUN-LOG。
- 2026-12-18 **编通待手测**：G-UX-EXPORT-PATH。
- 2026-12-18 **待你编译**：G-UX-FAIL-WORD。
- 2026-12-17 **待你编译**：G-NOTE-DEL。
- 2026-12-17 **待你编译**：G-NOTE-TXT。
- 2026-12-18 **编通待手测**：G-PE-SEC（已编译）。
- 2026-12-18 **待你编译**：G-PE-EXP。
- 2026-12-18 **手测 OK**：G-PE-IMP。
- 2026-12-18 **手测 OK**：G-PE-GO。

## 待办

### 宿主对齐（可按缺口）

（本模块无开放宿主缺口；队首见 [host-align-matrix](../arch/host-align-matrix.md) → M-BP `G-BP-EXCEPT`。）

### 挂起 · 壳面人话（唤醒：宿主主路径缺口清空后）

| ID | 要点 |
|----|------|
| G-UX-MENU-SINK | 【自有】顶栏按功能分层：禁 `续·N–M`；场景操作下沉右键；配置进 **设置** 页 Tab（调试/断点/扫表/显示/高级）；未接能力出顶栏。工具窗独立（看参/伪代码/CFG/MapDump/Source/旁观默认浮动）。编通待手测。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-DEBUG-PANE | 【自有】三槽 + 运行条主路径；左栏断点 Tab+列表；Tab 名调试/扫描/检视；会话摘要含 CIP（**G-UX-TITLE-SESSION**：进窗口标题，不占内容行）；无页内「A · 调试」；底栏更矮。空页/扫描横幅/检视条/打开文件对话框去掉账本号与 Init。附加进程窗标题不再写锚定/Titan；可按名称/PID/路径过滤；确定钮写「附加」。「其余」内分 符号/字符串/Trace/会话/系统/内存。其余页内按钮进「视图 → 其余」。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-SIDE-RAIL | 【自有】调试二级面左右竖条（断点/栈/线程/模块/其余/跟跳 · 寄存器/引用）；点开收起切换；底栏不占半屏。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [product-shell-wireframe.md](../arch/product-shell-wireframe.md) |
| G-UX-SPLIT-DISASM | 【自有】反汇左右栏可拖调宽（QSplitter）；收起只留竖条；宽记忆。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-SETTINGS-DLG | 【自有】设置=**独立浮动窗**（`makeIndependentDialog`+`show()`，禁 `exec()`/模式 Tab）；暗色 tipStyle；显示 Tab 真可调。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [product-shell-wireframe.md](../arch/product-shell-wireframe.md) · [doc-writing-rules.md](../arch/doc-writing-rules.md) §9 |
| G-UX-ALL-DLG | 【自有】内容工具窗全改独立浮动（禁 `exec()`）；系统 File/Input/Message 除外。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [doc-writing-rules.md](../arch/doc-writing-rules.md) §9 |
| G-UX-TITLE-SESSION | 【自有】会话摘要进系统窗口标题（`NovusLab — …`）；内容区不再占会话行。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [product-shell-wireframe.md](../arch/product-shell-wireframe.md) |
| G-UX-TITLE-TID | 【自有】标题带视图 `TID`；完全跑起来写「运行中」不再「调试中」；暂停跟 CIP。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-RUN-BP | 【自有】运行中右键断点/分析可点；补丁与改寄存器须闸停。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-SCAN-BAR | 【自有】扫描页顶功能栏露专项扫+结果主操作；菜单降级镜像（见 M-SCAN）。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [fb-scan-core.md](fb-scan-core.md) |
| G-UX-ZOOM-MEM | 【自有】Ctrl+滚轮字号与画布缩放写 QSettings 记忆（反汇/栈/寄存器/伪代码/Dump/CFG/跨模）。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-CORE-SVC | 【自有】皮·统一核·多客户端：Qt/MCP 同协议连 NovusCore；跨端=多客户端+可远程连核（非手机本地 Attach）。**层包**；先文档已落 [skin-core-multiclient.md](../arch/skin-core-multiclient.md)。写码另说开搞。仍欠：真外进程 · MCP 直连核 |
| G-MODAL-APK | 【自有】第二模态：APK/设备进程（Frida/JDWP/ceserver 旁路择一）；皮协议同骨架、引擎另挂。**挂起**：唤醒条件 = G-CORE-SVC 核外置主路径可用。加厚 [skin-core-multiclient.md](../arch/skin-core-multiclient.md) §5b |
| G-EDGE-LLM | 【自有】端侧主场：压缩阶梯 + 按场景动态选档/换块；叠 mesh 快/准分档。**挂起**：唤醒 = mesh/Ollama 稳 + 核可喂验真上下文。加厚 [skin-core-multiclient.md](../arch/skin-core-multiclient.md) §6c · [mesh-host-compute-vault.md](../arch/mesh-host-compute-vault.md) |
| G-UX-LOG-HUMAN | 【自有】底栏日志：启动「NovusLab 已启动」；显示去掉账本号/宿主方括号；头栏只留任务+清空；导出/复制/跟这一行在日志右键；过滤框写「过滤日志」。待你编译。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-UX-DEBUG-FAST | 【自有】打开 exe 进入调试：第一帧只出反汇/寄存器/断点/模块/线程/栈。句柄、扫串、内存图、符号树、灌 PE 等点「其余」或检视页再刷。Init 工人线程不再 BlockingQueued 等主线程。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-INSPECT-HOME | 【自有】检视空页居中加载 PE，不再写「用顶栏」。菜单 Path/API 不写未接通/I3。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-HELP-HUMAN | 【自有】帮助「还有哪些没接上」；灰能力弹窗不写账本号。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-EXTRA-GAP | 【自有】其余各页收走命令钮后不留空行；列表/PDB 框仍在。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-LOG-QUIET | 【自有】底栏：没问题不占行；仅结论/仅错误进筛选；未过滤不写可见计数。待你编译。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-UX-DEBUG-STUBS | 【自有】调试空列表：反汇/断点/模块/线程/栈/寄存器用人话占位，不写 N-04。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-SESSION-IDLE | 【自有】未附加且没有「将打开」时不占会话条。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-TASK-IDLE | 【自有】没事时底栏不写「无后台任务」。待你编译。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-UX-CTX-HINT | 【自有】这一停 Tab 与栈/模块/线程悬停人话，不写账本号。SEH 空列表「停住后列出」。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [fb-callstack.md](fb-callstack.md) · [fb-modules-ldr.md](fb-modules-ldr.md) · [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| G-UX-LOG-TIP | 【自有】底栏日志右键导出/复制/跟这一行悬停人话。待你编译。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-UX-VIEW-HINT | 【自有】视图菜单 Graph / Source / Trace / Call Stack 及导出·复制悬停人话，不写 FB/D。Graph 窗标题不写 L1。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [fb-graph.md](fb-graph.md) |
| G-UX-EXTRA-HINT | 【自有】其余 → 字符串（LDR/ASCII/UTF-16）、Trace、系统（句柄/特权/TCP）、会话（补丁/笔记/书签/标签/跟跳历史）悬停人话；空列表「停住后列出」或「还没有…」。SEH 空过滤同。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) · [fb-trace-view.md](fb-trace-view.md) · [fb-handles.md](fb-handles.md) · [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-UX-DIALOG-HINT | 【自有】首路径窗标题 / 导出另存为人话：Trace、调用栈、栈槽；导出断点/模块/线程/内存图/寄存器/Dump/扫描结果/冻行等不写 D/N/FB。反汇空「停住后列出」；引用「跟出边」悬停人话。断点/扫描归档导出墙仍后。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-VIEW-ANN | 【自有】视图菜单 Notes / Bookmarks / Labels / 最近跟跳 / 写字节 / NOP 悬停人话；内存图·Dump·Stack·栈 Dump 命令悬停去 D/FB。断点归档墙仍后。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-LOG-SRC | 【自有】首路径底栏句源端人话：复制 CIP/跳转/回 CIP/复制寄存器·调用栈·模块·线程·内存图·Dump·栈·日志、清空断点、粘贴 Soft、复制导出表不写 D★；跳转保留「未改正在执行的那一行」。归档断点复制墙仍后。待你编译。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-UX-PANEL-SRC | 【自有】面板/草图正文去账本：Source、导出表头、内存图区数、Dump/调用栈/Graph 头、线程列表头、寄存器脚注、视图线程旁注；下 Soft/HW/Mem、步过/步进、Trace 开录、清空表/结果/复制表行人话。归档墙仍后。待你编译。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) · [fb-source.md](fb-source.md) · [fb-map-dump.md](fb-map-dump.md) · [fb-callstack.md](fb-callstack.md) |
| G-UX-SESSION-WORD | 【自有】会话用语去「锚定」/Titan/Init/D39：附加成功、请先附加、调试结束·进程还在；脱离/停止/打开文件/附加进调试底栏人话；启动参数「保留映像基址」；反汇视图跳转旁注人话。归档墙仍后。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-RUN-LOG | 【自有】运行条/断点动作底栏去 DebugBackend 前缀：继续·步过·步进·暂停·首停；下/删 Soft·HW·Mem·日志断；条件写清；API 命中策略；字符串扫「匹配方式」；附加 Map/Dump 头与扫串截断人话。归档墙仍后。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-EXPORT-PATH | 【自有】常用导出成功底栏去「扫描：/AddressTable：/断点：」：扫描结果、表文本、冻/未冻/备注/分组、断点列表、.CT。复合 D★ 导出墙仍后。编通待手测。加厚 [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) · [fb-table-suite.md](fb-table-suite.md) · [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-FAIL-WORD | 【自有】面板读失败占位人话：TEB/栈槽/调用栈/SEH/Source/LDR/特权/句柄/TCP/字符串/模块/线程写「读不到 …」，不写「TEB失败」「枚举失败」式粘连。待你编译。加厚 [fb-meta-shell.md](fb-meta-shell.md) |

### 挂起（2026-12-16）

| ID | 要点 | 唤醒 |
|----|------|------|
| G-PLG-UNTAURI | 【自有】插件：打开的 exe 若是 Rust 编的，且里面是 Tauri 前端资源，用 [untauri](https://github.com/hbofz/untauri) 解包、改完再重打包。只动嵌进去的网页资源，不解 Rust 后端。普通 Rust exe（没有 Tauri 资源表）要明说做不到，不要假装解开。 | 插件宿主（账本 N-23 / F-22）定了之后再做这只插件 |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。

```mermaid
flowchart LR
  A[停住] --> B[壳可写]
  B --> C[左栏对齐刷新]
  C --> D[结论一行]
  E[继续/结束] --> F[写操作灰显]
```
