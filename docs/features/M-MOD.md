# M-MOD · 模块与 LDR

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

模块列表、PEB LDR、导出

## 附件 / FB 文档

- [fb-modules-ldr.md](fb-modules-ldr.md)
- [fb-module-strings.md](fb-modules-ldr.md)
- [fb-utf16-strings.md](fb-modules-ldr.md)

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
- 2026-12-15 N-19 子集：模块 ASCII 常驻；见 [fb-module-strings.md](fb-modules-ldr.md)。
- 2026-12-15 N-19 UTF-16 常驻；见 [fb-utf16-strings.md](fb-modules-ldr.md)。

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
| R-1038 | STR | 加厚 [fb-module-strings.md](fb-modules-ldr.md) / [fb-utf16-strings.md](fb-modules-ldr.md) |

- 2026-12-15 **编通待手测**：模块/LDR 导出路径 R-1001～1008 · 串导出路径 R-1031～1038。
- 2026-12-17 **手测 OK**：G-T4-MOD（随 G-T4-WALK）。
- 2026-12-18 **手测 OK**：G-MOD-WOW。
- 2026-12-21 **待你编译**：G-MOD-UNION（Enum∪LDR 补漏）。
- 2026-12-18 **手测 OK**：G-MOD-E32。
- 2026-12-18 **手测 OK**：G-MOD-X32。
- 2026-12-18 **手测 OK**：G-MOD-I32。
- 2026-12-18 **手测 OK**：G-MOD-T32。
- 2026-12-18 **手测 OK**：G-MOD-R32。
- 2026-12-18 **手测 OK**：G-MOD-D32。
- 2026-12-18 **手测 OK**：G-MOD-S32。
- 2026-12-18 **手测 OK**：G-MOD-C32。
- 2026-12-18 **手测 OK**：G-MOD-B32。
- 2026-12-18 **手测 OK**：G-MOD-F32。
- 2026-12-18 **手测 OK**：G-MOD-K32。
- 2026-12-18 **手测 OK**：G-MOD-P32。
- 2026-12-18 **手测 OK**：G-MOD-M32。
- 2026-12-18 **手测 OK**：G-MOD-H32。
- 2026-12-18 **手测 OK**：G-MOD-L32。
- 2026-12-18 **手测 OK**：G-MOD-Q32。
- 2026-12-18 **手测 OK**：G-MOD-V32。
- 2026-12-18 **手测 OK**：G-MOD-O32。
- 2026-12-18 **手测 OK**：G-MOD-N32。
- 2026-12-18 **手测 OK**：G-MOD-U32。
- 2026-12-18 **手测 OK**：G-MOD-J32。
- 2026-12-18 **手测 OK**：G-MOD-Y32。
- 2026-12-18 **手测 OK**：G-MOD-A32。
- 2026-12-18 **手测 OK**：G-MOD-Z32。
- 2026-12-18 **手测 OK**：G-MOD-G32。
- 2026-12-18 **手测 OK**：G-MOD-16。
- 2026-12-18 **手测 OK**：G-MOD-TB。
- 2026-12-18 **手测 OK**：G-MOD-SL。
- 2026-12-18 **手测 OK**：G-MOD-CS。
- 2026-12-19 **手测 OK**：G-MOD-HS。

| ID | 域 | 要点 |
|----|----|------|
| G-T4-MOD | T4 | 【NovusDbg】停住后，模块列表选中包含当前指令的那一条。这一条被过滤挡住时写「模块列表把这一条挡住了」，不选别的行。当前指令不在已枚举的模块里，不选中。双击、复制模块路径、Dump基址不改。手测 OK（随 G-T4-WALK · 2026-12-17）。仍欠：完整模块浏览器。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-WOW | MOD | 【NovusDbg】Wow64 停住后，模块列表在原 64 位行后面列出 32 位模块，前面一行「（32 位）」。双击、跟到基址仍认这一行的基址。这一侧没有时写「这一侧没有 32 位模块」。读失败写「32 位模块读不出来」。纯 64 位列表不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-UNION | MOD | 【NovusDbg】模块列表 Enum∪LDR：动态扩容 + PEB InLoadOrder 补漏（WebView 等）。待你编译。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-E32 | MOD | 【NovusDbg】选中 32 位模块点「跟到入口」，反汇跟到加载基址加 PE32 入口。底栏仍是「结论：跟到模块入口」。64 位模块仍走原来的 PE32+。入口是 0 或读不出头，仍写「这一模块没有入口」。没选中、未调试的拒绝句不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-X32 | MOD | 【NovusDbg】双击 32 位模块，导出表按 PE32 的导出目录列出「地址 名字」。地址是加载基址加 RVA。64 位模块仍按 PE32+。没有导出仍「（无导出目录）」。头读不出仍「（读 NT 头失败）」。跟到入口不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-I32 | MOD | 【NovusDbg】停在 32 位模块上点「导入表」，列出「DLL!函数  IAT=地址」。地址按 4 字节槽。序号导入仍写 ord#。64 位模块仍按 8 字节槽。没有导入仍「无导入目录」。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。导出表不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-T32 | MOD | 【NovusDbg】停在 32 位模块上点「TLS 回调」，列出「TLS cb#序号  0x地址」。回调按 4 字节指针。64 位模块仍按 8 字节指针。没有 TLS 仍「无 TLS 目录」。没有回调表仍「无 TLS 回调表」。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。导入表不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-R32 | MOD | 【NovusDbg】停在 32 位模块上点「重定位块」，列出「page 地址  entries  block」。页地址是加载基址加块 RVA。块格式与 64 位相同，目录按 PE32 读。64 位模块不改。没有重定位仍「无重定位目录」。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。TLS 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-D32 | MOD | 【NovusDbg】停在 32 位模块上点「调试目录」，列出「#序号 type=类型 addr=地址 size=大小」。地址是加载基址加原始数据 RVA。目录按 PE32 读，条目格式与 64 位相同。64 位模块不改。没有调试目录仍「无调试目录」。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。重定位不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-S32 | MOD | 【NovusDbg】停在 32 位模块上点「PE 摘要」，正文仍是「PE 摘要（L1）」加路径、基址、映像大小、入口 RVA、节数、子系统。这几项按 PE32 读。路径从 32 位模块取出。64 位摘要不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。调试目录不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-C32 | MOD | 【NovusDbg】停在 32 位模块上点「PE 段表」，列出「节名  VA=地址  VSz=大小  char=属性」。节表紧跟 PE32 可选头。64 位段表不改。不是 PE 仍「读 DOS 失败」。头读不出仍「读 NT 失败（需 PE64）」。停点不在模块里仍「tip 不在已知模块」。摘要不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-B32 | MOD | 【NovusDbg】停在 32 位模块上点「入口点」，反汇跟到加载基址加 PE32 入口。底栏仍是「Entry 0x地址 (RVA 0x入口)」。64 位不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。模块列表的「跟到入口」不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-F32 | MOD | 【NovusDbg】停在 32 位模块上点「PE 时间戳」，正文仍是「TimeDateStamp=0x值 (日期 UTC)」。值来自 PE32 文件头，和 64 位同一字段。64 位不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。入口点不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-K32 | MOD | 【NovusDbg】停在 32 位模块上点「PE CheckSum」，正文仍是「OptionalHeader.CheckSum=0x值（未重算，只读字段）」。值按 PE32 可选头读。64 位不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。时间戳不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-P32 | MOD | 【NovusDbg】停在 32 位模块上点「PE ImageBase」，正文仍是「ImageBase=0x值」。值是 PE32 可选头里的 4 字节镜像基址。64 位仍是 8 字节。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。Machine、Characteristics、DllCharacteristics 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-M32 | MOD | 【NovusDbg】停在 32 位模块上点「PE Machine」，正文仍是「Machine=0x值」。值来自 PE32 文件头，32 位程序常见 0x14c。64 位不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。Characteristics、DllCharacteristics、ImageBase 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-H32 | MOD | 【NovusDbg】停在 32 位模块上点「PE Characteristics」，正文仍是「Characteristics=0x值」。值来自 PE32 文件头，和 64 位同一字段。64 位不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。DllCharacteristics、Machine、ImageBase 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-L32 | MOD | 【NovusDbg】停在 32 位模块上点「PE DllCharacteristics」，正文仍是「DllCharacteristics=0x值」。值按 PE32 可选头读。64 位不改。头读不出仍「读 NT 失败」。停点不在模块里仍「tip 不在已知模块」。Characteristics、Machine、ImageBase 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-Q32 | MOD | 【NovusDbg】停在 32 位模块上点「模块字符串」，列出「0x地址  "文本"」。地址落在这块 32 位模块里。最多 400 条，每条至少 5 个可见字符。64 位不改。读不出仍「读模块失败」。没有串仍「未找到 ASCII 串」。停点不在模块里仍「tip 不在已知模块」。DllCharacteristics 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-V32 | MOD | 【NovusDbg】停在 32 位代码上点「SEH / .pdata」，列出「seh#序号  handler=地址  next=地址」。这是当前调试线程的异常注册链，最多 64 环。64 位模块仍列 .pdata。读不出链写「读不出 32 位异常链」。链空写「这一线程没有 SEH 链」。64 位没有 .pdata 仍「无 .pdata」。模块字符串不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-O32 | MOD | 【NovusDbg】停在 32 位代码上点「SEH / .pdata」，当前线程后面再列本进程其它线程。每个线程先写「TID=号」，当前线程写「TID=号  当前」。链行仍是「seh#序号  handler=地址  next=地址」。某一线程读不出写「读不出 32 位异常链」，链空写「这一线程没有 SEH 链」。只有当前线程时，这两种整表失败句不改。最多 32 个线程、每线程 64 环。64 位 .pdata 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-N32 | MOD | 【NovusDbg】32 位异常链每一行在 next 后面写处理函数所在模块短名。找不到写「（不在模块里）」。TID 行、失败句、64 位 .pdata 不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-U32 | MOD | 【NovusDbg】64 位 .pdata 每一行在大小后面写这块模块的短名。找不到写「（不在模块里）」。摘要行「SEH/UNWIND」不改。32 位异常链不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-J32 | MOD | 【NovusDbg】在「SEH / .pdata」这类地址列表里，双击没有地址的行（摘要、TID、读不出、没有链），底栏写「这一行没有地址」，窗口不关，不跟跳。有地址的行仍关掉并跟跳，底栏仍是「列表：跟跳 0x地址」。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-Y32 | MOD | 【NovusDbg】Graph、Trace、调用栈、笔记、书签、标签、Watches 这些列表里，双击没有地址的行也写「这一行没有地址」，窗口不关，不跟跳。有地址的行仍跟跳，成功句不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-A32 | MOD | 【NovusDbg】侧栏跟跳（SEH 开始、补丁、笔记、书签、标签、字符串、UTF-16、最近跟跳）地址为 0 时，底栏写「这一行没有地址」，不跟跳。有地址仍跟跳，成功句不改。SEH 结束仍是「这一行没有结束地址」。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-Z32 | MOD | 【NovusDbg】模块导出表里双击解析不出地址的行（摘要、无导出），底栏写「这一行没有地址」，窗口不关，不下 Soft 断点。有地址的行仍关掉并下断点，底栏仍是「导出→SoftBP：0x地址」。「跟到导出」不改。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-G32 | MOD | 【NovusDbg】侧栏字符串列表里双击解析不出地址的行（「停住后列出」），底栏写「这一行没有地址」，不跟跳。有地址的行仍跟跳，底栏仍是「String：跟跳 0x地址」。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-16 | MOD | 【NovusDbg】侧栏 UTF-16 列表里双击解析不出地址的行（「停住后列出」），底栏写「这一行没有地址」，不跟跳。有地址的行仍跟跳，底栏仍是「UTF16：跟跳 0x地址」。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-TB | MOD | 【NovusDbg】侧栏 TEB 列表里双击解析不出地址的行（「停住后列出」），底栏写「这一行没有地址」，不跟跳。有地址的行仍跟跳，底栏仍是「反汇：跳到 0x地址（未改正在执行的那一行）」。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-SL | MOD | 【NovusDbg】侧栏栈槽列表里双击解析不出地址的行（「停住后列出」），底栏写「这一行没有地址」，不跟跳。有地址的行仍跟跳，底栏仍是「反汇：跳到 0x地址（未改正在执行的那一行）」。跟到槽值仍是「这一槽没有值」。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-CS | MOD | 【NovusDbg】侧栏调用栈双击解析不出地址的行（「停住后列出」），底栏写「这一行没有地址」，不跟跳。有地址的行仍跟跳，底栏仍是「反汇：跳到 0x地址（未改正在执行的那一行）」。旁观栈共用这一下。手测 OK（2026-12-18）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-HS | MOD | 【NovusDbg】侧栏「SEH / .pdata」双击解析不出地址的行（「停住后列出」），底栏写「这一行没有地址」，不跟跳。有地址的行仍跟跳，底栏仍是「SEH Begin：跟跳 0x地址」。手测 OK（2026-12-19）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |

- 2026-12-19 **手测 OK**：G-MOD-XPT-EMPTY。
- 2026-12-21 **待你编译**：G-MOD-XPT-DLG · G-MOD-XPT-PKG · G-MOD-TREE。

| ID | 域 | 要点 |
|----|----|------|
| G-MOD-XPT-EMPTY | MOD | 【NovusDbg】无导出目录人话 + 基址/路径；仅序号导出列 `#`；窗标题带基址。手测 OK（2026-12-19）。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-XPT-DLG | MOD | 【自有】模块导出表独立浮动窗；同批地址列表族亦 `show()` 禁 `exec()`。待你编译。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-XPT-PKG | MOD | 【自有】模块函数包：同窗导出+导入，`[导出]`/`[导入]` 着色标记；双击跟跳（非 SoftBP）；Soft 断点另钮；过滤；coder_night + Ctrl+滚轮字号。待你编译。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |
| G-MOD-TREE | MOD | 【自有】侧栏=DLL 索引；导入/导出进独立函数包宽窗（可折叠）；**不开**检视后第四模式页（与磁盘 PE 检视分界）。待你编译。加厚 [fb-modules-ldr.md](fb-modules-ldr.md) |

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
