# M-THR · 线程 · TEB · 调用栈

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

TEB 字段、调用栈常驻、线程切换

## 附件 / FB 文档

- [fb-callstack.md](fb-callstack.md)
- [fb-seh.md](fb-seh.md)
- [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md)
- [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md)（线程操作：挂起 + 优先级）

## 交叉引用

- M-CPU（PC 跳转）
- M-BP（线程相关断点）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W3-241 | TEB | LastError |
| W2-132 | TEB | TlsPtr |
| W2-133 | TEB | EnvPtr |
| W2-134 | TEB | StackBase |
| W2-135 | TEB | StackLimit |
| W3-245 | TEB | Self |
| W3-246 | TEB | ClientId |
| W2-138 | TEB | PEB* |
| W2-139 | TEB | 刷新按钮 |
| W2-140 | TEB | TID行 |
| W3-121 | STK | 常驻列表 |
| W3-122 | STK | 刷新按钮 |
| W3-123 | STK | 双击跳转 |
| W3-124 | STK | buildStackSlotRows |
| W3-125 | STK | 地址解析 |
| W4-235 | STK | 未调试 |
| W3-127 | STK | 随模块刷新 |
| W3-128 | STK | 导出需求 |
| W3-129 | STK | 复制需求 |
| W3-130 | STK | 与对话框对齐 |
| W3-242 | TEB | Tls |
| W3-243 | TEB | Env |
| W3-244 | TEB | Stack |
| W3-247 | TEB | PEB |
| W3-248 | TEB | 刷新 |
| W3-249 | TEB | TID |
| W3-250 | TEB | 回归 |
| W4-081 | CS | 常驻列表 |
| W4-082 | CS | 刷新 |
| W4-083 | CS | 双击PC跳转 |
| W4-084 | CS | buildCallStackFrames |
| W4-085 | CS | 未调试 |
| W4-086 | CS | 随模块刷新 |
| W4-087 | CS | 空帧 |
| W4-078 | CS | 与对话框对齐 |
| W4-079 | CS | 导出需求 |
| W4-080 | CS | 复制需求 |
| W4-241 | STK | 常驻 |
| W4-242 | STK | 刷新 |
| W4-233 | STK | 双击 |
| W4-234 | STK | 回归 |
| W4-236 | STK | 对齐 |
| W4-237 | STK | 导出 |
| W4-238 | STK | 复制 |
| W4-239 | STK | 空 |
| W4-240 | STK | 文档 |
| W2-142 | TEB | TlsPtr（去重并入） |
| W2-143 | TEB | EnvPtr（去重并入） |
| W2-148 | TEB | PEB*（去重并入） |
| W2-149 | TEB | 刷新按钮（去重并入） |
| W2-150 | TEB | TID行（去重并入） |
| W3-131 | STK | 常驻列表（去重并入） |
| W3-132 | STK | 刷新按钮（去重并入） |
| W3-133 | STK | 双击跳转（去重并入） |
| W3-134 | STK | buildStackSlotRows（去重并入） |
| W3-135 | STK | 地址解析（去重并入） |
| W4-255 | STK | 未调试（去重并入） |
| W3-137 | STK | 随模块刷新（去重并入） |
| W3-138 | STK | 导出需求（去重并入） |
| W3-139 | STK | 复制需求（去重并入） |
| W3-140 | STK | 与对话框对齐（去重并入） |
| W3-261 | TEB | LastError（去重并入） |
| W3-262 | TEB | Tls（去重并入） |
| W3-263 | TEB | Env（去重并入） |
| W3-264 | TEB | Stack（去重并入） |
| W3-267 | TEB | PEB（去重并入） |
| W3-268 | TEB | 刷新（去重并入） |
| W3-269 | TEB | TID（去重并入） |
| W3-270 | TEB | 回归（去重并入） |
| W4-091 | CS | 常驻列表（去重并入） |
| W4-092 | CS | 刷新（去重并入） |
| W4-093 | CS | 双击PC跳转（去重并入） |
| W4-094 | CS | buildCallStackFrames（去重并入） |
| W4-095 | CS | 未调试（去重并入） |
| W4-096 | CS | 随模块刷新（去重并入） |
| W4-097 | CS | 空帧（去重并入） |
| W4-098 | CS | 与对话框对齐（去重并入） |
| W4-099 | CS | 导出需求（去重并入） |
| W4-100 | CS | 复制需求（去重并入） |
| W4-251 | STK | 常驻（去重并入） |
| W4-252 | STK | 刷新（去重并入） |
| W4-253 | STK | 双击（去重并入） |
| W4-254 | STK | 回归（去重并入） |
| W4-256 | STK | 对齐（去重并入） |
| W4-257 | STK | 导出（去重并入） |
| W4-258 | STK | 复制（去重并入） |
| W4-259 | STK | 空（去重并入） |
| W4-260 | STK | 文档（去重并入） |
| R-201 | TEB | TEB 基址 |
| R-202 | TEB | StackBase |
| R-203 | TEB | StackLimit |
| R-204 | TEB | Self |
| R-205 | TEB | ClientId |
| R-206 | TEB | PEB 指针 |
| R-207 | TEB | 当前 TID |
| R-208 | TEB | 切换线程刷新（连刷 TEB/栈槽/调用栈；StackWalk 跟视图 TID） |
| R-209 | TEB | 导出 |
| R-210 | TEB | 复制 |
| R-361 | SEH | 常驻面板（与 TEB/调用栈同列） |
| R-362 | SEH | 枚举当前 tip 模块 `.pdata`（复用 `buildSehRows`） |
| R-363 | SEH | 行：序号 · Begin..End；双击跟 Begin |
| R-364 | SEH | 刷新按钮 + 视图菜单 |
| R-365 | SEH | 子串过滤 |
| R-366 | SEH | 复制面板 |
| R-367 | SEH | 导出 txt |
| R-368 | SEH | 失败/无 .pdata 明文；未调试占位；断开占位 |
| R-451 | STK | 栈槽值尝试 SymFromAddr |
| R-452 | STK | 行尾 `; 符号` 旁注 |
| R-453 | STK | 每窗符号查找上限 |
| R-454 | STK | 0 值不查符号 |
| R-455 | STK | 刷新栈槽仍带旁注 |
| R-456 | STK | 复制/导出含旁注 |
| R-457 | STK | 失败静默（无符号不报错） |
| R-458 | STK | 文档对照 |
| R-561 | THR | 线程列表多选 |
| R-562 | THR | 「挂起线程」对选中批量 Suspend |
| R-563 | THR | 「恢复线程」对选中批量 Resume |
| R-564 | THR | 引擎线程仍拒绝挂起 |
| R-565 | THR | 底栏结论：成功/失败计数 |
| R-566 | THR | 行 UserRole 存 TID |
| R-567 | THR | 无选中诚实提示 |
| R-568 | THR | 文档 |
| R-631 | THR | 线程列表优先级列（只读） |
| R-632 | THR | 显示 GetThreadPriority 口语档（Idle/Normal/…） |
| R-633 | THR | 失败/未知诚实「—」 |
| R-634 | THR | 刷新线程时同刷优先级 |
| R-635 | THR | 复制/导出行含优先级 |
| R-636 | THR | 引擎线程同样显示（不另禁） |
| R-637 | THR | 本刀不改优先级（无写入口） |
| R-638 | THR | 文档对照 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| R-641 | THR | 选中线程可改优先级（写入口） |
| R-642 | THR | 口语档菜单：Idle/Lowest/Below/Normal/Above/Highest/TimeCritical |
| R-643 | THR | SetThreadPriority；失败明文 |
| R-644 | THR | 闸停可写才可操作 |
| R-645 | THR | 底栏结论：成功/失败 |
| R-646 | THR | 改后刷新优先级列 |
| R-647 | THR | 无选中诚实提示 |
| R-648 | THR | 文档对照 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| R-701 | THR | 「挂起全部非引擎」 |
| R-702 | THR | 遍历 pid 线程；跳过 engine |
| R-703 | THR | 底栏成功/跳过/失败计数 |
| R-704 | THR | 「恢复全部非引擎」 |
| R-705 | THR | 闸停可写 |
| R-706 | THR | 操作后刷新列表 |
| R-707 | THR | 本刀不做完整挂起态列 GUI |
| R-708 | THR | 文档对照 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| R-721 | THR | 线程行尾挂起态标 `[挂起]`（只读，易取则做） |
| R-722 | THR | 刷新/挂起/恢复后同步标 |
| R-723 | THR | engine 行不另禁显示 |
| R-724 | THR | 复制/导出行含标 |
| R-725 | THR | 取不到挂起计数则「—」诚实 |
| R-726 | THR | 与 pri 列不冲突 |
| R-727 | THR | 本刀不做完整挂起态列 GUI |
| R-728 | THR | 加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| R-751 | STK | 栈槽旁注加「模块短名」（有则） |
| R-752 | STK | 与符号旁注同刷 |
| R-753 | STK | 0 值/失败静默 |
| R-754 | STK | 复制/导出含模块短名 |
| R-755 | STK | 性能帽与符号查找同级 |
| R-756 | STK | 未调试占位不回归 |
| R-757 | STK | 本刀不做完整参数解码 |
| R-758 | STK | 加厚 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 本批：`setupThrPanels`（TEB/栈槽/调用栈复制导出 + UserRole 双击跟址）· 切线程连刷 · 调用栈跟视图 TID · 线程命令行入布局。细节见 [fb-callstack.md](fb-callstack.md)。
- 2026-12-15 N-14 子集：SEH / `.pdata` 常驻（过滤/复制/导出/双击 Begin；停住同刷）。见 [fb-seh.md](fb-seh.md)。
- 2026-12-15 N-17 栈槽符号旁注；见 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md)。
- 2026-12-15 N-11 线程操作（选中挂起 · 全部非引擎 · 优先级）；见 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md)。
- 2026-12-15 **编通待手测**：挂起态行标 R-721～728 · 栈槽模块短名 R-751～758。

### 已交付 · 本批加厚（编通待手测）

| ID | 域 | 要点 |
|----|----|------|
| R-811 | STK | 调用栈帧旁注模块短名（有则） |
| R-812 | STK | 与帧符号同刷 |
| R-813 | STK | 0/失败静默 |
| R-814 | STK | 复制/导出含模块短名 |
| R-815 | STK | 切 TID 后同刷 |
| R-816 | STK | 未调试占位不回归 |
| R-817 | STK | 本刀不做完整 CallStack GUI |
| R-818 | STK | 加厚 [fb-callstack.md](fb-callstack.md) |
| R-881 | SEH | `.pdata` 行尾旁注长度/跨度（End−Begin） |
| R-882 | SEH | 刷新/过滤后旁注不丢 |
| R-883 | SEH | 复制/导出含旁注 |
| R-884 | SEH | 无 .pdata 诚实不回归 |
| R-885 | SEH | 双击仍跟 Begin |
| R-886 | SEH | 未调试占位 |
| R-887 | SEH | 本刀不做完整异常链 |
| R-888 | SEH | 加厚 [fb-seh.md](fb-seh.md) |

- 2026-12-15 **编通待手测**：调用栈模块短名 R-811～818 · SEH 跨度旁注 R-881～888。

| ID | 域 | 要点 |
|----|----|------|
| R-891 | STK | 栈槽「Dump选中」→ MapDump 工作台跟槽值/槽址 |
| R-892 | STK | 无选中/0 值诚实拒 |
| R-893 | STK | 与双击跟反汇不打架 |
| R-894 | STK | 跳转后 hex 刷新 |
| R-895 | STK | 未调试诚实拒 |
| R-896 | STK | 复制/导出不回归 |
| R-897 | STK | 本刀不做完整参数解码 |
| R-898 | STK | 加厚 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md) |
| R-931 | STK | 调用栈「Dump 帧PC」→ MapDump 跟选中帧 PC |
| R-932 | STK | 无选中诚实拒 |
| R-933 | STK | 与双击跟反汇不打架 |
| R-934 | STK | 切 TID 后仍可用 |
| R-935 | STK | 未调试诚实拒 |
| R-936 | STK | 模块短名旁注不回归 |
| R-937 | STK | 本刀不做完整 CallStack GUI |
| R-938 | STK | 加厚 [fb-callstack.md](fb-callstack.md) |

- 2026-12-15 **编通待手测**：栈槽 Dump选中 R-891～898 · 调用栈 Dump 帧PC R-931～938。

| ID | 域 | 要点 |
|----|----|------|
| R-1021 | SEH | 「Dump选中」→ MapDump 跟 Begin |
| R-1022 | SEH | 无选中/0 诚实拒 |
| R-1023 | SEH | 与双击跟反汇不打架 |
| R-1024 | SEH | 跳转后 hex 刷新 |
| R-1025 | SEH | 跨度旁注不回归 |
| R-1026 | SEH | 复制/导出不回归 |
| R-1027 | SEH | 本刀不做完整异常链 |
| R-1028 | SEH | 加厚 [fb-seh.md](fb-seh.md) |

- 2026-12-15 **编通待手测**：SEH Dump选中 R-1021～1028。

| ID | 域 | 要点 |
|----|----|------|
| R-1101 | TEB | TEB 导出记住上次路径（QSettings） |
| R-1102 | TEB | 空路径回落默认文件名 |
| R-1103 | TEB | 失败不写坏路径 |
| R-1104 | TEB | 导出跟可见行 |
| R-1105 | TEB | 与栈/调用栈键不打架 |
| R-1106 | TEB | 复制不回归 |
| R-1107 | TEB | 本刀不做完整 TEB 浏览器 |
| R-1108 | TEB | 加厚本模块摘要（无新微文） |
| R-1121 | SEH | SEH 导出记住上次路径（QSettings） |
| R-1122 | SEH | 空路径回落默认文件名 |
| R-1123 | SEH | 失败不写坏路径 |
| R-1124 | SEH | 导出跟可见过滤行 |
| R-1125 | SEH | Dump选中不回归 |
| R-1126 | SEH | 复制不回归 |
| R-1127 | SEH | 本刀不做完整异常链 |
| R-1128 | SEH | 加厚 [fb-seh.md](fb-seh.md) |

- 2026-12-15 **编通待手测**：TEB 导出路径 R-1101～1108 · SEH 导出路径 R-1121～1128。

| ID | 域 | 要点 |
|----|----|------|
| R-1141 | STK | 栈槽导出记住上次路径（QSettings） |
| R-1142 | STK | 空路径回落默认文件名 |
| R-1143 | STK | 失败不写坏路径 |
| R-1144 | STK | 导出跟可见行 |
| R-1145 | STK | 与 TEB/调用栈键不打架 |
| R-1146 | STK | 复制不回归 |
| R-1147 | STK | 本刀不做完整参数解码 |
| R-1148 | STK | 加厚 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md) |
| R-1151 | STK | 调用栈导出记住上次路径（分键） |
| R-1152 | STK | 空路径回落默认文件名 |
| R-1153 | STK | 失败不写坏路径 |
| R-1154 | STK | 导出跟可见行 |
| R-1155 | STK | Dump 帧PC 不回归 |
| R-1156 | STK | 复制不回归 |
| R-1157 | STK | 本刀不做完整 CallStack GUI |
| R-1158 | STK | 加厚 [fb-callstack.md](fb-callstack.md) |
| R-1201 | THR | 线程列表导出记住上次路径（QSettings） |
| R-1202 | THR | 空路径回落默认文件名 |
| R-1203 | THR | 失败不写坏路径 |
| R-1204 | THR | 与 TEB/栈键不打架 |
| R-1205 | THR | 挂起/优先级不回归 |
| R-1206 | THR | 复制不回归 |
| R-1207 | THR | 本刀不做完整挂起态列 GUI |
| R-1208 | THR | 加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |

- 2026-12-15 **编通待手测**：栈槽/调用栈导出路径 R-1141～1158 · 线程导出路径 R-1201～1208。

| ID | 域 | 要点 |
|----|----|------|
| R-1261 | STACK | 栈 Dump（CSP）导出记住上次路径（`stackDumpExport`） |
| R-1262 | STACK | 空路径回落默认文件名 |
| R-1263 | STACK | 失败不写坏路径 |
| R-1264 | STACK | CSP 无效诚实拒 |
| R-1265 | STACK | 与栈槽列表导出不打架 |
| R-1266 | STACK | 复制栈不回归 |
| R-1267 | STACK | 本刀不做完整参数解码 |
| R-1268 | STACK | 加厚 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md) |

- 2026-12-15 **编通待手测**：栈 Dump 导出路径 R-1261～1268。

| ID | 域 | 要点 |
|----|----|------|
| R-1331 | CALL | 菜单「导出调用栈」接 `callStackExport`（与面板同键） |
| R-1332 | CALL | 空路径回落默认文件名 |
| R-1333 | CALL | 失败不写坏路径 |
| R-1334 | CALL | 未调试诚实拒 |
| R-1335 | CALL | 与面板导出不打架 |
| R-1336 | CALL | 复制不回归 |
| R-1337 | CALL | 本刀不做完整 CallStack GUI |
| R-1338 | CALL | 加厚 [fb-callstack.md](fb-callstack.md) |

- 2026-12-15 **编通待手测**：菜单调用栈导出路径 R-1331～1338。
- 2026-12-16 **编通待手测**：G-THR-RET。
- 2026-12-16 **编通待手测**：G-THR-SP。
- 2026-12-16 **编通待手测**：G-THR-SLOT。
- 2026-12-16 **编通待手测**：G-THR-TID。
- 2026-12-16 **编通待手测**：G-THR-PEEK。
- 2026-12-16 **编通待手测**：G-THR-PAIR。
- 2026-12-16 **编通待手测**：G-THR-TWO。
- 2026-12-17 **待你编译**：G-THR-COPY。
- 2026-12-17 **待你编译**：G-THR-XOUT。
- 2026-12-17 **待你编译**：G-SEH-END。
- 2026-12-17 **待你编译**：G-SEH-BEG。
- 2026-12-17 **待你编译**：G-THR-FRAME。
- 2026-12-17 **待你编译**：G-THR-CIP。
- 2026-12-17 **待你编译**：G-THR-TIDCOPY。
- 2026-12-17 **待你编译**：G-THR-RETCOPY。
- 2026-12-17 **待你编译**：G-THR-SYM。
- 2026-12-17 **待你编译**：G-THR-SPCOPY。
- 2026-12-17 **手测 OK**：G-T4-FRAME（随层包）。
- 2026-12-17 **手测 OK**：G-T4-THR（随层包）。
- 2026-12-17 **手测 OK**：G-T4-WALK（用户「测试通过」）。
- 2026-12-17 **待你编译**：G-SEH-ENDCOPY。
- 2026-12-17 **待你编译**：G-STK-AT。
- 2026-12-17 **待你编译**：G-STK-VAL。
- 2026-12-17 **待你编译**：G-TEB-DUMP。
- 2026-12-18 **待你编译**：G-UX-STACK-HINT。

| ID | 域 | 要点 |
|----|----|------|
| G-THR-RET | CALL | 【NovusDbg】调用栈跟返回：帧行带返回地址，点「跟返回」反汇到那一条，不继续跑。没有返回地址就拒绝。双击仍跟 PC。步出、Dump 帧PC 不改。编通待手测。仍欠：完整调用栈 GUI、按线程分列、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-SP | CALL | 【NovusDbg】调用栈跟栈：帧行带栈地址，点「跟栈」，同一个 Dump 工作台跟到该址。没有栈地址就拒绝。跟返回、双击、Dump 帧PC、步出不改。编通待手测。仍欠：完整调用栈 GUI、按线程分列、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-SLOT | CALL | 【NovusDbg】看这一帧的槽：选中调用栈帧后，栈槽列表改从这一帧的栈址读。没有栈地址就拒绝。刷新栈槽仍回到当前 CSP。跟栈、跟返回、双击不改。编通待手测。仍欠：完整调用栈 GUI、按线程分列、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-TID | CALL | 【NovusDbg】调用栈标题写明视图线程 TID。取不到就写「线程未知」，不编号码。切线程后标题跟着变。帧行和跟返回、跟栈、看槽不改。编通待手测。仍欠：按线程分列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-PEEK | CALL | 【NovusDbg】旁观另一条线程的栈：选中线程行点「看这条线程的栈」，调用栈换成那一列帧，标题带「旁观」。不切视图线程。读不到就拒绝。刷新回到视图线程。双击线程仍整页切换。编通待手测。仍欠：多列并排、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-PAIR | CALL | 【NovusDbg】旁观时视图栈留下：点「看这条线程的栈」，下面另开「旁观 · TID」，上面的视图栈不动。选中的就是视图线程就拒绝。读不到不改上面。收回旁观、切线程、继续跑会收起下面那列。复制导出仍只带视图栈。编通待手测。仍欠：两条以上并排、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-TWO | CALL | 【NovusDbg】再钉一条：旁观列已经有一条时，再点「看这条线程的栈」把另一条放进「再钉 · TID」，不换掉旁观。第三条会换掉再钉的那条。视图线程、读不到，两列都不改。收回旁观两列一起收。编通待手测。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-COPY | CALL | 【NovusDbg】复制旁观：旁观列或再钉列在时，点「复制旁观」，剪贴板带上这些列的标题和帧。两列都没有就拒绝。复制调用栈、导出调用栈仍只带视图栈。待你编译。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-XOUT | CALL | 【NovusDbg】导出旁观：旁观列或再钉列在时，点「导出旁观」，这两列的标题和帧写成文件，并记住上次路径。两列都没有就拒绝。复制旁观、复制调用栈、导出调用栈不改。待你编译。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-SEH-END | SEH | 【NovusDbg】跟结束：选中一条带 `.. 0x` 的 .pdata 行，点「跟结束」，反汇跟到结束地址。没选中或这一行没有结束地址就拒绝。双击仍跟 Begin。Dump选中仍跟 Begin。待你编译。仍欠：完整异常链、x86 SEH。加厚 [fb-seh.md](fb-seh.md) |
| G-SEH-BEG | SEH | 【NovusDbg】复制开始：选中一条 .pdata 行，点「复制开始」，剪贴板只有开始地址。没选中或是提示行，写「请先选中 SEH 行」。没有开始地址写「这一行没有开始地址」。复制仍是整表。跟结束仍跟结束。双击仍跟 Begin。待你编译。仍欠：完整异常链、x86 SEH。加厚 [fb-seh.md](fb-seh.md) |
| G-THR-FRAME | CALL | 【NovusDbg】复制这一帧：选中调用栈、旁观或再钉里的一帧，点「复制这一帧」，剪贴板只有这一行。没选中写「请先选中一帧」。复制、导出仍是整列视图栈。待你编译。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-CIP | THR | 【NovusDbg】跟这条指令：选中线程行，点「跟这条指令」，反汇跟到这一行写下的 CIP。没选中写「请先选中线程」。CIP 是问号或 0，写「这条线程的指令读不到」。不切换视图线程。双击仍切线程。待你编译。仍欠：完整挂起态列 GUI。加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| G-THR-MAIN | THR | 【自有】线程行标 `[主线程]`（Titan 入口线程）；表头说明；挂起口语去 engine。待你编译。加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| G-THR-STEP | THR | 【自有】步进跟视图线程（临时挂起其它）；闸停跟事件 TID；线程行 RIP/EIP 大写。待你编译。加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| G-THR-TIDCOPY | THR | 【NovusDbg】复制线程号：选中一条线程，点「复制线程号」，剪贴板只有这个十进制 TID。没选中或是表头，写「请先选中线程」。跟这条指令、双击、挂起不改。待你编译。仍欠：完整挂起态列 GUI。加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| G-THR-RETCOPY | CALL | 【NovusDbg】复制返回：选中调用栈、旁观或再钉里的一帧，点「复制返回」，剪贴板只有返回地址。没选中写「请先选中一帧」。没有返回地址写「这一帧没有返回地址」。跟返回仍去反汇。复制这一帧仍是整行。待你编译。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-SYM | CALL | 【NovusDbg】复制符号：选中调用栈、旁观或再钉里的一帧，点「复制符号」，剪贴板是「模块!符号」，可带位移，不带地址。没选中写「请先选中一帧」。符号是问号或没有，写「这一帧没有符号」。复制这一帧仍是整行。复制返回仍是返回地址。跟返回不改。待你编译。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-THR-SPCOPY | CALL | 【NovusDbg】复制栈址：选中调用栈、旁观或再钉里的一帧，点「复制栈址」，剪贴板只有这一帧的栈地址。没选中写「请先选中一帧」。没有栈地址写「这一帧没有栈地址」。复制返回仍是返回地址。跟栈仍打开 Dump，且仍要闸停。待你编译。仍欠：任意多列、完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-T4-FRAME | T4 | 【NovusDbg】停住后，调用栈选中当前这一帧（最上头那条有地址的帧）。没有帧或只有失败提示时不选中。步过后再停，选中跟着当前帧。双击仍跟 PC。跟返回、复制栈址不改。手测 OK（随 G-T4-WALK · 2026-12-17）。仍欠：完整调用栈 GUI、按线程分列、参数解码。加厚 [fb-callstack.md](fb-callstack.md) |
| G-T4-THR | T4 | 【NovusDbg】停住后，线程列表选中当前停住的那一条（视图 TID）。这一条被过滤挡住时写「线程列表把这一条挡住了」，不选别的行。列表里没有这个 TID，不选中。双击仍切视图线程。跟这条指令、复制线程号不改。手测 OK（随 G-T4-WALK · 2026-12-17）。仍欠：完整挂起态列 GUI。加厚 [fb-thread-suspend-batch.md](fb-thread-suspend-batch.md) |
| G-T4-WALK | T4 | 【NovusDbg】层包：停住后调用栈、模块、线程选中对得上这一停，底栏一句「结论：这一停对得上」，不再叠三句。模块过滤挡住写「模块列表把这一条挡住了」；线程过滤挡住写「线程列表把这一条挡住了」。跟跳目标跟当前行或 CIP 箭头，成功写「跟到跳转目标」；都没有箭头写「当前行无跟跳目标」。手测 OK（用户 2026-12-17「测试通过」· **子集 / 非宿主调用栈全集**）。仍欠：完整调用栈 GUI、参数解码。加厚 [fb-callstack.md](fb-callstack.md) · [fb-modules-ldr.md](fb-modules-ldr.md) · [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-SEH-ENDCOPY | SEH | 【NovusDbg】复制结束：选中一条 .pdata 行，点「复制结束」，剪贴板只有结束地址。没选中或是提示行，写「请先选中 SEH 行」。没有结束地址写「这一行没有结束地址」。复制开始仍是开始地址。跟结束仍跟结束。双击仍跟 Begin。待你编译。仍欠：完整异常链、x86 SEH。加厚 [fb-seh.md](fb-seh.md) |
| G-STK-AT | STK | 【NovusDbg】跟槽址：选中栈槽，点「跟槽址」，同一个 Dump 工作台打开 @ 后面的槽地址。没选中写「请先选中栈槽」。没有 @ 地址写「这一槽没有地址」。Dump选中和双击仍跟槽值。待你编译。仍欠：完整参数名解码。加厚 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md) |
| G-STK-VAL | STK | 【NovusDbg】跟槽值：选中栈槽，点「跟槽值」，反汇跟到 = 后面的值。没选中或是提示行，写「请先选中栈槽」。值是 0 或没有等号，写「这一槽没有值」。未调试写「请先进入调试」。跟槽址仍打开槽地址的 Dump。Dump选中仍跟槽值进 Dump。双击仍跟槽值。待你编译。仍欠：完整参数名解码。加厚 [fb-stack-sym-annotate.md](fb-stack-sym-annotate.md) |
| G-TEB-DUMP | TEB | 【NovusDbg】Dump这行：选中带地址的 TEB 行，点「Dump这行」，同一个 Dump 工作台打开这一行的地址。没选中写「请先选中 TEB 行」。没有地址写「这一行没有地址」。双击仍跟反汇。复制、导出不改。待你编译。仍欠：完整 TEB 字段浏览器。写入本枢纽，不新开微文。 |

## 开搞 · 2026-12-17（G-TEB-DUMP · 待你编译）

TEB 面板里选中一条带地址的行，点 **Dump这行**。同一个 Dump 工作台打开这一行的地址，底栏写「结论：Dump 跟到 TEB 行」。没选中，写「请先选中 TEB 行」。这一行没有地址，比如只有 `TID=`，写「这一行没有地址」。双击仍跟反汇。复制、导出不改。完整 TEB 字段浏览器仍后。TEB 没有单独父面，写在本枢纽，不新开微文。

```mermaid
flowchart LR
  A[选中 TEB 行] --> B[Dump这行]
  B --> C{这一行有地址?}
  C -->|无| D[底栏拒绝]
  C -->|有| E[Dump 打开该址]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 双击只进反汇 | 点「Dump这行」打开这块内存 |
| 主路径 | 地址要手抄进 Dump | 工作台跟到这一行的地址 |
| 失败 | 无这颗按钮 | 没选中或没有地址就拒绝 |

## 待办

### 宿主对齐（可按缺口）

| ID | 域 | 要点 |
|----|----|------|
| G-CALL-ARGS | CALL | 【NovusDbg】调用栈帧行尾「参」最多 4 字（顶帧 x64 寄存器 / 其它读栈）。待你编译。仍欠：结构体展开。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-NAMED | CALL | 【NovusDbg】有 PDB 形参名时「参」写成 名=值（最多 4）；无则仍纯十六进制。待你编译。仍欠：结构体展开。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-TYPE | CALL | 【NovusDbg】有 PDB 时「参」尽量 名:类型=值（指针/基类型短名）；跟参仍吃 0x。待你编译。仍欠：结构体展开。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-GUI | CALL | 【NovusDbg】调用栈多列表格（# / 地址 / 模块!符号 / 返回 / 栈 / 参）；双击与旁观列不改。待你编译。仍欠：停靠拖拽。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-THEME | CALL | 【自有】调用栈弹窗+侧栏：CoderNight、Ctrl+滚轮缩字、人话列说明；无符号/`|详`。待你编译。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-COLS | CALL | 【NovusDbg】按线程横排：视图 / 旁观 / 再钉左右分列；收回旁观收起旁列。待你编译。仍欠：停靠拖拽。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-FOLLOWARG | CALL | 【NovusDbg】双击「参」列或「跟参」→ Dump 跟第一个非零参值。待你编译。仍欠：结构体展开。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-ARGN | CALL | 【NovusDbg】参1～参4 按序号 Dump 跟第 N 个非零参值；跟参=参1。待你编译。仍欠：结构体展开。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-MANY | CALL | 【NovusDbg】旁观最多 4 列（旁观/再钉/旁3/旁4）。待你编译。已加厚见 G-CALL-INF。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-PEEKN | CALL | 【NovusDbg】旁观动态列最多 8。待你编译。已加厚见 G-CALL-INF。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-INF | CALL | 【NovusDbg】旁观列不封顶：同 TID 刷新、新 TID 新开、不换末列。待你编译。已加厚见 G-CALL-CLOSE。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-PARAM | CALL | 【NovusDbg】「看参」弹窗列出帧形参最多 16（列旁注仍 4）；双击 Dump。待你编译。已加厚见 G-CALL-STRUCT。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-CLOSE | CALL | 【NovusDbg】旁列标题 × 只收回这一列；空位可再钉；收回旁观仍全收。待你编译。已加厚见 G-CALL-MOVE。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-MOVE | CALL | 【NovusDbg】旁列 ←/→ 与邻列对调；到边提示。待你编译。已加厚见 G-CALL-DRAG。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DRAG | CALL | 【NovusDbg】旁列标题拖到另一列换位。待你编译。仍欠：独立停靠窗。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-STRUCT | CALL | 【NovusDbg】看参：指针→UDT 一层 `.字段=值`（最多 6）；列不展开。待你编译。已加厚见 G-CALL-NEST。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-NEST | CALL | 【NovusDbg】看参嵌套：成员指针→UDT 再一层（共≤2 层）。待你编译。仍欠：更深嵌套。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-ARRAY | CALL | 【NovusDbg】看参数组：前≤8 元 `[i]=值`；类型旁注 `T[N]`。待你编译。仍欠：多维/动态长度。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-VALUDT | CALL | 【NovusDbg】看参值传 UDT：按栈槽展开字段。待你编译。已加厚见 G-CALL-REGUDT。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-REGUDT | CALL | 【NovusDbg】看参：寄存器内 UDT≤8 按位拆字段。待你编译。已加厚见 G-CALL-FLOAT。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-POP | CALL | 【NovusDbg】旁列「窗」弹出浮动快照；双击跟 PC。待你编译。已加厚见 G-CALL-DOCK。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK | CALL | 【NovusDbg】旁列「窗」→ QDockWidget 停泊；同 TID 闸停同步刷。待你编译。已加厚见 G-CALL-DOCK-GEO。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-GEO | CALL | 【NovusDbg】旁观 Dock 几何按 TID 写入 QSettings，再开灌回。待你编译。已加厚见 G-CALL-DOCK-AREA。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-AREA | CALL | 【NovusDbg】旁观 Dock 停靠区（左/右/上/下）按 TID 持久化。待你编译。已加厚见 G-CALL-DOCK-STATE。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-STATE | CALL | 【NovusDbg】主窗 saveState/geometry 持久化；旁观 Dock 再开 restoreState。待你编译。已加厚见 G-CALL-DOCK-TAB。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-TAB | CALL | 【NovusDbg】多旁观非浮动 Dock tabify 成标签。待你编译。已加厚见 G-CALL-DOCK-SPLIT。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-SPLIT | CALL | 【NovusDbg】有 dockState 不强制 tabify；异侧记 solo。待你编译。已加厚见 G-CALL-DOCK-BTN。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-BTN | CALL | 【NovusDbg】旁观 Dock 标题栏叠/拆/×。待你编译。已加厚见 G-CALL-DOCK-DRAG。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-DRAG | CALL | 【NovusDbg】AllowTabbedDocks + GroupedDragging 拖标签换序。待你编译。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-VARARG | CALL | 【NovusDbg】具名≥4 多窥栈字，看参插入 …。待你编译。仍欠：真变参标记。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-THIS | CALL | 【NovusDbg】PDB 首个无名指针形参标 this。待你编译。仍欠：完整 thiscall 图。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-FLOAT | CALL | 【NovusDbg】顶帧 float/double 按槽吃 XMM0–3 + 十进制旁注。待你编译。已加厚见 G-CALL-VECTORCALL。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-VECTORCALL | CALL | 【NovusDbg】__vectorcall：GPR/XMM 分计，浮点至 XMM5。待你编译。已加厚见 G-CALL-HVA。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-HVA | CALL | 【NovusDbg】vectorcall 下 float/double[2-4] 连占 XMM。待你编译。已加厚见 G-CALL-YMM。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-YMM | CALL | 【NovusDbg】vectorcall 下 m256/float[8] 读 YMM 高 128。待你编译。已加厚见 G-CALL-M512。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-M512 | CALL | 【NovusDbg】vectorcall 下 m512/float[16] 读 ZMM 高 256。待你编译。已加厚见 ZMM16。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-ZMM16 | CALL | 【NovusDbg】ZMM16–21 整颗；m512 在 ZMM0–5 满后回落。待你编译。已加厚见 KMASK。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-KMASK | CALL | 【NovusDbg】看参 mmask/opmask ← k1–k7（XSTATE）。待你编译。加厚 [fb-callstack.md](fb-callstack.md) |
| G-CALL-DOCK-HANDLE | CALL | 【NovusDbg】旁观 Dock 标题 ⠿ 拖把手撕浮动。待你编译。加厚 [fb-callstack.md](fb-callstack.md) |

### 挂起 · 壳面人话（唤醒：宿主主路径缺口清空后）

| ID | 域 | 要点 |
|----|----|------|
| G-UX-STACK-PANE | STK | 【自有】「栈」Tab 只留 TEB / 栈槽 / 调用栈 / SEH；笔记补丁书签进「其余」。页内命令墙收进顶栏「视图 → 栈」和右键。标题去掉「常驻」。待你编译。加厚 [fb-callstack.md](fb-callstack.md) |
| G-UX-STACK-MENU | STK | 【自有】「视图 → 栈」改调用栈/栈槽/TEB/SEH 分层，低频进「更多」。待你编译。加厚 [fb-callstack.md](fb-callstack.md) · [fb-meta-shell.md](fb-meta-shell.md) |
| G-UX-STACK-HINT | STK | 【自有】调用栈/旁观/SEH 命令悬停去 G-THR/G-SEH 账本：复制这一帧·返回·栈址·符号、看这一帧的槽、旁观开/收/复制/导出、旁观·再钉列表、跟结束、复制开始/结束。待你编译。加厚 [fb-callstack.md](fb-callstack.md) |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。

```mermaid
flowchart LR
  A[双击线程] --> B[视图 TID]
  B --> C[TEB刷新]
  B --> D[栈槽刷新]
  B --> E[调用栈StackWalk]
  C --> F[复制/导出]
  E --> G[双击跟PC]
```
