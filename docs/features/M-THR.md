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

## 待办

| ID | 域 | 要点 |
|----|----|------|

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
