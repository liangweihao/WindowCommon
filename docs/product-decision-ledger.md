# 新产品 · 已拍板账本

> 产品入口：`WindowCommon/NovusLab/`（临时代号）  
> 方法：product-behavior-grind · 2026-12-11  
> 状态：`open` = 已拍板未验收 · `done` = **本切片**已落地+手测 OK · `parked` = 显式挂起  
> **重要（用户声明 · 2026-12-13）**：`done` **≠** 与 NovusDbg/ForgeLab 功能全集对齐完毕。  
> 已做过的切片仍须 **召回** 与 **功能差异对照**；禁止把薄刀 `done` 读成「宿主同名能力已齐」。  
> **出处**：凡 **新入账** 的 open/parked/切片/磨合子项须遵守下方 [出处规则（D34）](#出处规则d34)；旧行不强制一次性补全。

| ID | 已确认期望（口语） | 状态 | 来源 |
|----|-------------------|------|------|
| D1 | 产品入口在 WindowCommon 独立目录；仓 = 共享核 + 产品壳；ForgeLab / NovusDbg 仍各仓 | open | 1A |
| D2 | v0「结合」= 统一大 UI 壳（不是双 exe 启动器） | open | 2B |
| D3 | 节奏：先功能/边界 → 再以 UI/UX 入库推里程；撞墙可回磨合 | open | 节奏 |
| D4 | 主任务 A+B：调试看懂行为 **且** 找值/表驱动 | open | 3 A+B |
| D5 | 前期要总线框；皮可后补；UX 目的 = 能调试、能用、能发现问题 | open | 4C+说明 |
| D6 | 先弄清核心、两端差集、如何补、先补谁，再扩实现 | open | Q5 |
| D7 | 补序：壳导航线框 → 附加 → PE/Path → K2 调试 → K3 扫描 | open | 6A |
| D8 | K2/K3 **不做早期嵌宿主窗**（嵌套税高、细节易丢） | open | 7B |
| D9 | 自有 L-UI + L-会话；L-引擎默认复用；撞墙再自研最小块 | open | 8A |
| D10 | 调试面覆盖目标对齐 Novus CPU 级野心（防做着丢失） | open | 9C |
| D11 | 9C 操作定义 = **全集入账**，≠ 首包实现全集；未做项必须在账本可见 | open | 10A |
| D12 | **同轮两张防丢总账**：A=Novus · **B=ForgeLab**（不是「还没轮到 FL」） | open | 11A |
| D13 | 主结构=**顶栏模式切换** A/B/W；单主窗换中区；会话条常在（12A） | open | 排版 |
| D14 | 启动第一屏=**附加优先空态**；模式条已在，不藏 B（13A） | open | 排版 |
| D15 | 未接通=**灰锚+tooltip+可开账本列表**；禁止默藏（14A） | open | 排版 |
| D16 | B 扫描进行中切走 A：**扫描继续**；底栏任务态可见（15A） | done | 分层 · **专项手测 OK**（2026-12-12） |
| D17 | 断开后主区：**最后一帧只读** + 「重新附加」（16A） | open | 分层 |
| D18 | 未附加点 B：进 B **空布局** + 横幅先附加（17A） | open | 分层 |
| D19 | **M0=18B**：壳+附加+PE+A 子集 + **真扫描→结果→地址表** + 灰锚/断开；真扫进 M0 | open | 首里程 |
| D20 | 临时代号 **NovusLab**；目录建议 `WindowCommon/NovusLab/`（19A） | open | 命名 |
| D21 | M0 引擎：**A=外进程调试后端（P1）+ B=外进程扫描 worker（P3）**（20B） | open | 引擎 |
| D22 | 壳 UI = **Qt Widgets + MSVC**（21A；开搞确认） | open | 栈 |
| — | **并入注记（origin e12900c）**：远端曾用 D23–D28 写「核心复用 / nvheadless / 文档先于码 / F1–F5 / 选程 / F1 真附加」，与本机 D23–D49 **撞号**。映射：远端 D23→本 D9+D42；D24→D21+D40（先同进程过渡）；D25→D26–D32；D26→D37；D27–D28→**D33 已实现**（Titan 仍 D41）。细则：[m0-engine-prep.md](m0-engine-prep.md) | parked | merge 2026-12-12 |
| D23 | M0 真化顺序（**42A 改口**）：**锚定/真附加 → A 调试阶段（对齐 Novus）→ B 扫描阶段（对齐 ForgeLab）**；**wc_pe/W 可并行或后插**，权重≠主链 | open | 下一刀 · 非「最小」 |
| D24 | M0/索引/能力线/L-线 **现况回写**（对齐 D49/D50 手测与 D51/D52 码态；标 L-检视缺） | open | 文档 · **2026-12-12 回写包已落**；待抽检后可标 done |
| D25 | 外进程传输（原 Q22）：**parked · 待讨论**；须按稳定性+扩展性再拍 | parked | 传输 |
| D26 | ForgeLab / NovusDbg **核心技术思路文档不得漏**；须有索引可点 | open | 知识防丢 |
| D27 | 下一刀节奏：**先 G1+G2 短核心思路文，再真附加**（25A / 改口自 25C） | open | 节奏 · 短文已落；下一刀=真附加 |
| D28 | 传输讨论焦点：稳定性 **与** 扩展性同等（26C）；仍 parked 至专项磨合 | parked | 传输 |
| D29 | 三元约束：**文档保真** · **发现问题/创新** · **服务 NovusLab 新产品** — 不可只取一角 | open | 方法 |
| D30 | 文档卫生：凡推进必写清 **现况 / 待办方向**；改节奏或落地后 **回写旧文**，禁止过时当真相 | open | 文档 |
| D31 | G1+G2 短文按四块结构落笔（30A）：现况·核心思路·NovusLab 切开·待办方向 | done | 文档 · 2026-12-12 |
| D32 | 31B→32C→33A：G1/G2 **加厚** + **G3 全文**（复用/自研/禁止）；补齐后再另轮谈开搞 | done | 文档 · 2026-12-12 |
| D33 | D23 第一刀=**进程锚定**（35A）：同进程真 pid/路径/arch；成功=Running；非 Titan；运行控制仍禁用 | done | 码+手测已过 · 刷状态（2026-12-13） |
| D34 | Open/子节点 **出处强制**：父 · 取自 · 依据 · 是否新能力；无出处不得★推荐 | done | 37A · 2026-12-12 |
| D35 | 取自/依据若已知 **NovusDbg / ForgeLab** 结构或逻辑：须写清模块/符号/分层，并回写 G1/G2/G3 或切片表；禁止只写仓名 | done | 38A 附带 · 2026-12-12 |
| D36 | 会话契约 + 已知坑 SSOT：`novuslab-session-contract.md`；修正 Running≠调试；手测不急、文档先细 | done | 40A · 2026-12-12 |
| D37 | 节奏=**按阶段对齐参考**（Novus/FL 已在），**禁止「最小实现」叙事**；阶段可重，终态对齐账本全集；阶段未做项必须仍可见（叠 D11） | done | 42A + 用户改口 · 2026-12-12 |
| D38 | 多参考展开：**重合→一条产品线**；**差异→待合并新线**；**冲突→磨合谁优谁劣**。禁止理解成 A/B「双轨同时开工」。磨合产出须含 **流程说明（改后怎么走）** | done | 纠正 44B 误读 · 2026-12-12 |
| D39 | 调试出口（48A-1）：Attach **`KillOnExit=false`**；脱离 vs 停止 | done | 随 D50 手测 · 刷状态（2026-12-13） |
| D40 | 开码落点（49A）：同进程工人线程 DebugLoop **过渡**；D28 仍 parked | done | 过渡已落地 · 刷状态（2026-12-13） |
| D41 | 开码第一刀（**50A+50B**）：`DebugRunning` + 反汇+寄存器 | done | 随 D50 · 刷状态（2026-12-13） |
| D42 | 引擎依赖：vendor 拷贝 Titan+zydis | done | 已拷+编通 · 刷状态（2026-12-13） |
| D43 | 开搞细则：进入调试 + continue | done | 随 D50 · 刷状态（2026-12-13） |
| D44 | 先只 vendor 拷贝+编通 | done | 编通已过 · 刷状态（2026-12-13） |
| D45 | 展开 L-扫描表文档 | done | line-L-scan 已落 · 刷状态（2026-12-13） |
| D46 | H1 自开读柄 + E1 C++ 扫核 | done | novus_scan 已落 · 刷状态（2026-12-13） |
| D47 | 开扫第一刀：精确值 dword + 工人线程 | done | 随 D49 · 刷状态（2026-12-13） |
| D48 | 先扫核+编通/冒烟 | done | 编通已过 · 刷状态（2026-12-13） |
| D49 | 接假桩（**60A→61A**）：`ScanWorkerClient` 工人线程调 `novus_scan`；真 hits + cancel；会话 pid（H1）；**不做** NextScan/表改冻/调试接壳 | done | 61A · **手测 OK**（能扫到 · 2026-12-12）· [scan-stub-replace.md](scan-stub-replace.md) |
| D50 | 调试接壳（**63A→64A**）：`DebugRunning` + 进入调试 + 工人 Titan attach + 首停 Zydis/寄存器 + continue + D39 两出口；**不做**断点 UI/Init | done | 64A · **手测 OK**（进入→反汇→脱离/停止 · 2026-12-12）· [debug-shell-wire.md](debug-shell-wire.md) |
| D51 | 再过滤（**66A–71A**）：`nextExact` + Worker `lastHits_` +「再次扫描」+ smoke | done | [next-scan-core.md](next-scan-core.md) · **手测 OK**（再次扫描 · 2026-12-12） |
| D52 | 地址表（**73A–76A**）：加入+改值+冻结；壳 `AddressTableClient` + 核 `writeDword`/`DwordFreezeService` | done | 76A · [address-table-wire.md](address-table-wire.md) · **手测 OK**（2026-12-12） |
| D53 | 调试加厚 · StepOver（★A）：闸上 Titan `StepOver` + 二次停住刷快照；断点 UI/Init **仍可见** | done | [debug-step-over.md](debug-step-over.md) · **手测 OK**（2026-12-12） |
| D54 | 简单断点 UI（★A）：【NovusDbg】SoftBP 双击下断+列表+删+命中闸；HW/条件/Init **仍可见** | done | [debug-simple-bp.md](debug-simple-bp.md) · **手测 OK**（2026-12-12） |
| D55 | 【NovusDbg】Init（★A+★B）：`InitDebugW`+DebugLoop+系统断+cmdline/cwd；DLL **仍可见** | done | [debug-init.md](debug-init.md) · **手测 OK**（2026-12-12） |
| D56 | 【NovusDbg】StepInto（★A）：闸上 `StepInto` + 工具栏步入；条件断点 **仍可见** | done | [debug-step-into.md](debug-step-into.md) · **手测 OK**（2026-12-12） |
| D57 | 【NovusDbg】条件断点（★C）：vendor ExpressionParser + Lab Titan 原子 + SoftBP；符号/exprfunc/HW **仍可见** | done | [debug-cond-bp.md](debug-cond-bp.md) · **手测 OK**（2026-12-12） |
| D58 | 【NovusDbg】硬件断点（★A）：执行型 HW（DR 槽）+ 列表可辨 + 命中闸；写断/memBP **仍可见** | done | [debug-hw-bp.md](debug-hw-bp.md) · **手测 OK**（2026-12-12） |
| D59 | 【NovusDbg】写硬件断点（★A）：WRITE+SIZE_1 + 列表 HW-W + 手输址；memBP/DLL **仍可见** | done | [debug-hw-write.md](debug-hw-write.md) · **手测 OK**（2026-12-12） |
| D60 | 【NovusDbg】内存断点（★A）：Mem 写断 + 基址/长度；DLL Init/符号 **仍可见** | done | [debug-mem-bp.md](debug-mem-bp.md) · **手测 OK**（2026-12-12） |
| D61 | 【NovusDbg】DLL Init（★A）：`InitDLLDebugW`+现闸；Reserve/符号 **仍可见** | done | [debug-dll-init.md](debug-dll-init.md) · **手测 OK**（2026-12-13） |
| D62 | 【NovusDbg】Mem-R/X（★A+同批 X）：`UE_MEMORY_READ/EXECUTE` | done | [debug-mem-read.md](debug-mem-read.md) · **手测 OK**（2026-12-13） |
| D63 | 【NovusDbg】写 HW size（★A）：1/2/4/8 | done | [debug-hw-size.md](debug-hw-size.md) · **手测 OK**（2026-12-13） |
| D64 | 同批 A–F：薄 mod + Reserve + 帮助 + HW/Mem 条件 + 导出原子 + Graph/Source | done | [debug-next-batch.md](debug-next-batch.md) · **手测 OK**（2026-12-13） |
| D65 | 扫线加深 + API 命中策略（★A+B）：多宽度/变动值 + 命中不停闸 | done | [debug-scan-api-batch.md](debug-scan-api-batch.md) · **手测 OK**（2026-12-13） |
| D66 | 薄 Trace + 一层指针扫（★C+D）；**子集 done ≠ Trace/指针全集**；深指针/全 Trace **仍可见** | done | [debug-trace-ptr.md](debug-trace-ptr.md) · **手测 OK**（2026-12-13）· 对照表已写 |
| D67 | 停住上下文：模块+线程+调用栈（★A+B+C）；**子集 done ≠ 完整视图** | done | [debug-context-batch.md](debug-context-batch.md) · **手测 OK**（2026-12-13） |
| D68 | Memory map + Dump（★A+B）；**子集 done ≠ 完整 Map/Dump** | done | [debug-memview-batch.md](debug-memview-batch.md) · **手测 OK**（2026-12-13） |
| D69 | 地址表多宽度 + 薄 AOB（★A+B）；**子集 done ≠ 完整表/AOB** | done | [scan-table-aob-batch.md](scan-table-aob-batch.md) · **手测 OK**（2026-12-13） |
| D70 | 未知初始 + 再次增减（★A+B）；**子集 done ≠ 全扫描模式** | done | [scan-unknown-delta-batch.md](scan-unknown-delta-batch.md) · **手测 OK**（2026-12-13） |
| D71 | 表存盘 + 二层指针（★A+B）；**子集 done ≠ 真.CT/三层+** | done | [scan-persist-ptr2-batch.md](scan-persist-ptr2-batch.md) · **手测 OK**（2026-12-13） |
| D72 | 切换线程 + 栈数据（★A+B）；**子集 done ≠ 完整 Threads/Stack** | done | [debug-thread-stack-batch.md](debug-thread-stack-batch.md) · **手测 OK**（2026-12-13） |
| D73 | 字符串扫 + 表分组标签（★A+B）；**子集 done ≠ 字符串全集/分组树** | done | [scan-string-group-batch.md](scan-string-group-batch.md) · **手测 OK**（2026-12-13） |
| D74 | 线程挂起/恢复 + 列表 CIP（★A+B）；子集 ≠ 全集 | done | [debug-thread-ctrl-batch.md](debug-thread-ctrl-batch.md) · **手测 OK**（2026-12-13） |
| D75 | 区间 Between + Float（★A+B）；子集 ≠ 全集 | done | [scan-between-float-batch.md](scan-between-float-batch.md) · **手测 OK**（2026-12-13） |
| D76 | 模糊字符串 + 大于/小于（★A+B）；子集 ≠ 全集 | done | [scan-fuzzy-cmp-batch.md](scan-fuzzy-cmp-batch.md) · **手测 OK**（2026-12-13） |
| D77 | 真.CT XML + 分组树（★A+B）；子集 ≠ 全集 | done | [scan-ct-grouptree-batch.md](scan-ct-grouptree-batch.md) · **手测 OK**（2026-12-13） |
| D78 | Double + 通配字符串（★A+B）；子集 ≠ 全集 | done | [scan-double-wildcard-batch.md](scan-double-wildcard-batch.md) · **手测 OK**（2026-12-13） |
| D79 | 三层指针 + 增减量（★A+B）；子集 ≠ 全集 | done | [scan-ptr3-delta-batch.md](scan-ptr3-delta-batch.md) · **手测 OK**（2026-12-13） |
| D80 | Float 舍入 + 分组折叠（★A+B）；子集 ≠ 全集 | done | [scan-round-fold-batch.md](scan-round-fold-batch.md) · **手测 OK**（2026-12-13） |
| D81 | 拖拽改组 + % 增减（★A+B）；子集 ≠ 全集 | done | [scan-drag-pct-batch.md](scan-drag-pct-batch.md) · **手测 OK**（2026-12-13） |
| D82 | 薄 exprfunc + Trace regs（★A+B）；子集 ≠ 全集 | done | [debug-expr-trace-batch.md](debug-expr-trace-batch.md) · **手测 OK**（2026-12-13） |
| D83 | 字符串正则 + 薄 dis.*（★A+B）；子集 ≠ 全集 | done | [scan-regex-dis-batch.md](scan-regex-dis-batch.md) · **手测 OK**（2026-12-13） |
| D84 | 薄 AA + UTF-16 正则（★A+B）；子集 ≠ 全集 | done | [scan-aa-utf16re-batch.md](scan-aa-utf16re-batch.md) · **手测 OK**（2026-12-13） |
| D85 | 四层指针 + Trace 导出/多寄存器（★A+B）；子集 ≠ 全集 | done | [scan-ptr4-trace-batch.md](scan-ptr4-trace-batch.md) · **手测 OK**（2026-12-13） |
| D86 | AA 加厚 + dis.* 加厚（★A+B）；子集 ≠ 全集 | done | [scan-aa-dis-batch.md](scan-aa-dis-batch.md) · **手测 OK**（2026-12-13） |
| D87 | mem.* 读 + 薄 Path（Lab Trace）（★A+B）；子集 ≠ 全集 | done | [debug-mem-path-batch.md](debug-mem-path-batch.md) · **手测 OK**（2026-12-13） |
| D88 | AA aobscan + dis 助记符薄（★A+B）；子集 ≠ 全集 | done | [scan-aob-dis-batch.md](scan-aob-dis-batch.md) · **手测 OK**（2026-12-13） |
| D89 | AOB 限模块 + Dump 多类型（★A+B）；子集 ≠ 全集 | done | [scan-dump-batch.md](scan-dump-batch.md) · **手测 OK**（2026-12-13） |
| D90 | mem 字符串读 + AA aobreplace（★A+B）；子集 ≠ 全集 | done | [mem-aobreplace-batch.md](mem-aobreplace-batch.md) · **手测 OK**（2026-12-13） |
| D91 | Float 位数窗 + dis 操作数（★A+B）；子集 ≠ 全集 | done | [scan-floatdigits-disop-batch.md](scan-floatdigits-disop-batch.md) · **手测 OK**（2026-12-13） |
| D92 | 地址表一级子项 + mem 写串（★A+B）；子集 ≠ 全集 | done | [table-memwrite-batch.md](table-memwrite-batch.md) · **手测 OK**（2026-12-13） |
| D93 | 表指针跟随 + aobreplace 限模块（★A+B）；子集 ≠ 全集 | done | [table-ptr-aobmod-batch.md](table-ptr-aobmod-batch.md) · **手测 OK**（2026-12-13） |
| D94 | 指针扫入表 + sym.name（★A+B）；多级链/符号树/汇编码 **仍可见**；子集 ≠ 全集 | done | [ptr-sym-batch.md](ptr-sym-batch.md) · **手测 OK**（2026-12-13） |
| D95 | 日志导出 + Path ticnd 薄自动灌步（★A+B）；完整 Log/真 Trace **仍可见**；子集 ≠ 全集 | done | [log-path-auto-batch.md](log-path-auto-batch.md) · **手测 OK**（2026-12-13） |
| D96 | Dump 写回 + 地址表备注（★A+B）；完整 Dump 编辑器/汇编码 **仍可见**；子集 ≠ 全集 | done | [dump-desc-batch.md](dump-desc-batch.md) · **手测 OK**（2026-12-13） |
| D97 | mem.write* + ThinAa 薄助记符（★A+B）；真汇编码/`{$}` **仍可见**；子集 ≠ 全集 | done | [memwrite-aa-mnem-batch.md](memwrite-aa-mnem-batch.md) · **手测 OK**（2026-12-13） |
| D98 | sym.fromname + 扫描结果过滤（★A+B）；符号树/完整结果面板 **仍可见**；子集 ≠ 全集 | done | [symfrom-filter-batch.md](symfrom-filter-batch.md) · **手测 OK**（2026-12-13） |
| D99 | 日志清空/过滤 + 地址表刷新读值（★A+B）；独立 Log/自动刷表 **仍可见**；子集 ≠ 全集 | done | [log-table-refresh-batch.md](log-table-refresh-batch.md) · **手测 OK**（2026-12-13） |
| D100 | 模块导出表 + 地址表 Dump 此址（★A+B）；符号树/完整 MemoryBrowser **仍可见**；子集 ≠ 全集 | done | [exports-tabledump-batch.md](exports-tabledump-batch.md) · **手测 OK**（2026-12-13） |
| D101 | 闸上改寄存器 + 多级指针链入表（★A+B）；完整寄存器 UI/CUDA/孙项树 **仍可见**；子集 ≠ 全集 | done | [reg-ptrchain-batch.md](reg-ptrchain-batch.md) · **手测 OK**（2026-12-13） |
| D102 | 导出双击 SoftBP + 地址表过滤（★A+B）；符号树/完整表查询 **仍可见**；子集 ≠ 全集 | done | [exportbp-tablefilter-batch.md](exportbp-tablefilter-batch.md) · **手测 OK**（2026-12-13） |
| D103 | Memory map 过滤/Dump + 复制址（★A+B）；完整 Map GUI **仍可见**；子集 ≠ 全集 | done | [memmap-copyaddr-batch.md](memmap-copyaddr-batch.md) · **手测 OK**（2026-12-13） |
| D104 | 断点列表过滤 + 全表冻结/解冻（★A+B）；完整 BP 管理器 **仍可见**；子集 ≠ 全集 | done | [bpfilter-freezeall-batch.md](bpfilter-freezeall-batch.md) · **手测 OK**（2026-12-13） |
| D105 | 清空全部断点 + 清空地址表（★A+B）；完整 BP/表管理器 **仍可见**；子集 ≠ 全集 | done | [clearbp-cleartable-batch.md](clearbp-cleartable-batch.md) · **手测 OK**（2026-12-13） |
| D106 | 模块列表过滤 + 地址表仅冻（★A+B）；符号树 **仍可见**；子集 ≠ 全集 | done | [modfilter-frozenonly-batch.md](modfilter-frozenonly-batch.md) · **手测 OK**（2026-12-13） |
| D107 | 导出断点列表 + 导出地址表文本（★A+B）；完整 BP/CT 套件 **仍可见**；子集 ≠ 全集 | done | [exportbp-exporttable-batch.md](exportbp-exporttable-batch.md) · **手测 OK**（2026-12-13） |
| D108 | 线程列表过滤 + 结果批量复制址（★A+B）；完整 Threads/结果面板 **仍可见**；子集 ≠ 全集 | done | [thrfilter-copyresults-batch.md](thrfilter-copyresults-batch.md) · **手测 OK**（2026-12-13） |
| D109 | 复制 CIP + 结果全部入表（★A+B）；完整 CPU/结果管理器 **仍可见**；子集 ≠ 全集 | done | [copycip-addall-batch.md](copycip-addall-batch.md) · **手测 OK**（2026-12-13） |
| D110 | 导出调用栈 + 粘贴址入表（★A+B）；完整 CallStack/导入器 **仍可见**；子集 ≠ 全集 | done | [exportstack-pasteaddr-batch.md](exportstack-pasteaddr-batch.md) · **手测 OK**（2026-12-13） |
| D111 | 导出模块列表 + 删除全部冻结行（★A+B）；符号树/按组删 **仍可见**；子集 ≠ 全集 | done | [exportmod-delfrozen-batch.md](exportmod-delfrozen-batch.md) · **手测 OK**（2026-12-13） |
| D112 | 导出 Memory map + 清空扫描结果（★A+B）；完整 Map/结果管理器 **仍可见**；子集 ≠ 全集 | done | [exportmap-clearresults-batch.md](exportmap-clearresults-batch.md) · **手测 OK**（2026-12-13） |
| D113 | 粘贴 SoftBP + 导出扫描结果（★A+B）；完整 BP/结果套件 **仍可见**；子集 ≠ 全集 | done | [pastesoft-exportresults-batch.md](pastesoft-exportresults-batch.md) · **手测 OK**（2026-12-13） |
| D114 | 导出线程列表 + 复制表行（★A+B）；完整 Threads/表多选 **仍可见**；子集 ≠ 全集 | done | [exportthr-copytablerow-batch.md](exportthr-copytablerow-batch.md) · **手测 OK**（2026-12-13） |
| D115 | 反汇跳转 + 表行再加入（★A+B）；完整跟跳/表克隆 **仍可见**；子集 ≠ 全集 | done | [gotodisasm-duprow-batch.md](gotodisasm-duprow-batch.md) · **手测 OK**（2026-12-13） |
| D116 | 导出寄存器 + 删除未冻行（★A+B）；完整寄存器 UI **仍可见**；子集 ≠ 全集 | done | [exportregs-rmunfrozen-batch.md](exportregs-rmunfrozen-batch.md) · **手测 OK**（2026-12-13） |
| D117 | 回到 CIP + 导出冻结行（★A+B）；完整跟跳栈 **仍可见**；子集 ≠ 全集 | done | [returncip-exportfrozen-batch.md](returncip-exportfrozen-batch.md) · **手测 OK**（2026-12-13） |
| D118 | 导出 Dump + 粘贴备注（★A+B）；完整 Dump 编辑器 **仍可见**；子集 ≠ 全集 | done | [exportdump-pastedesc-batch.md](exportdump-pastedesc-batch.md) · **手测 OK**（2026-12-13） |
| D119 | CIP 下 SoftBP + 复制冻址（★A+B）；完整 BP/表多选 **仍可见**；子集 ≠ 全集 | done | [softcip-copyfrozen-batch.md](softcip-copyfrozen-batch.md) · **手测 OK**（2026-12-13） |
| D120 | 导出栈 Dump + 全部分组折叠/展开（★A+B）；完整 Stack/树 **仍可见**；子集 ≠ 全集 | done | [exportstack-foldall-batch.md](exportstack-foldall-batch.md) · **手测 OK**（2026-12-13） |
| D121 | 导出 Graph + 清除全部分组（★A+B）；完整 CFG **仍可见**；子集 ≠ 全集 | done | [exportgraph-cleargroups-batch.md](exportgraph-cleargroups-batch.md) · **手测 OK**（2026-12-13） |
| D122 | 复制断点址 + 表行统计（★A+B）；完整 BP/表仪表 **仍可见**；子集 ≠ 全集 | done | [copybpaddr-tablestats-batch.md](copybpaddr-tablestats-batch.md) · **手测 OK**（2026-12-13） |
| D123 | 导出 Source + 清除全部备注（★A+B）；完整 Source **仍可见**；子集 ≠ 全集 | done | [exportsrc-cleardesc-batch.md](exportsrc-cleardesc-batch.md) · **手测 OK**（2026-12-13） |
| D124 | 复制 Graph + 导出未冻行（★A+B）；完整 CFG **仍可见**；子集 ≠ 全集 | done | [copygraph-exportunfrozen-batch.md](copygraph-exportunfrozen-batch.md) · **手测 OK**（2026-12-13） |
| D125 | 复制调用栈 + 复制未冻址（★A+B）；完整 CallStack **仍可见**；子集 ≠ 全集 | done | [copycallstack-copyunfrozen-batch.md](copycallstack-copyunfrozen-batch.md) · **手测 OK**（2026-12-13） |
| D126 | 复制寄存器 + 复制全部表址（★A+B）；完整寄存器 UI **仍可见**；子集 ≠ 全集 | done | [copyregs-copyalltable-batch.md](copyregs-copyalltable-batch.md) · **手测 OK**（2026-12-13） |
| D127 | 复制 Map + 粘贴分组（★A+B）；完整 Map GUI **仍可见**；子集 ≠ 全集 | done | [copymap-pastegroup-batch.md](copymap-pastegroup-batch.md) · **手测 OK**（2026-12-13） |
| D128 | 复制模块 + 导出有备注行（★A+B）；符号树 **仍可见**；子集 ≠ 全集 | done | [copymod-exportdesc-batch.md](copymod-exportdesc-batch.md) · **手测 OK**（2026-12-13） |
| D129 | 复制线程 + 导出有分组行（★A+B）；完整 Threads **仍可见**；子集 ≠ 全集 | done | [copythr-exportgrouped-batch.md](copythr-exportgrouped-batch.md) · **手测 OK**（2026-12-13） |
| D130 | 复制 Dump + 复制分组名（★A+B）；完整 Dump 编辑器 **仍可见**；子集 ≠ 全集 | done | [copydump-copygroups-batch.md](copydump-copygroups-batch.md) · **手测 OK**（2026-12-13） |
| D131 | 复制栈 Dump + 导出无分组行（★A+B）；完整 Stack/组树 **仍可见**；子集 ≠ 全集 | done | [copystack-exportungrouped-batch.md](copystack-exportungrouped-batch.md) · **手测 OK**（2026-12-13） |
| D132 | 复制 Source + 复制有备注址（★A+B）；完整 Source **仍可见**；子集 ≠ 全集 | done | [copysrc-copydescaddr-batch.md](copysrc-copydescaddr-batch.md) · **手测 OK**（2026-12-13） |
| D133 | 复制反汇 + 复制有分组址（★A+B）；完整 CPU/组树 **仍可见**；子集 ≠ 全集 | done | [copydisasm-copygroupedaddr-batch.md](copydisasm-copygroupedaddr-batch.md) · **手测 OK**（2026-12-13） |
| D134 | 复制 Trace + 复制日志（★A+B）；完整 Trace/Log **仍可见**；子集 ≠ 全集 | done | [copytrace-copylog-batch.md](copytrace-copylog-batch.md) · **手测 OK**（2026-12-13） |
| D135 | 复制断点列表 + 删无备注行（★A+B）；完整 BP/回收站 **仍可见**；子集 ≠ 全集 | done | [copybp-rmnodesc-batch.md](copybp-rmnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D136 | 复制导出表 + 结果统计（★A+B）；符号树/结果仪表 **仍可见**；子集 ≠ 全集 | done | [copyexports-resultstats-batch.md](copyexports-resultstats-batch.md) · **手测 OK**（2026-12-13） |
| D137 | 复制 Soft 断点 + 备注统计（★A+B）；完整 BP 分类/备注仪表 **仍可见**；子集 ≠ 全集 | done | [copysoftbp-descstats-batch.md](copysoftbp-descstats-batch.md) · **手测 OK**（2026-12-13） |
| D138 | 复制 HW 断点 + 反转冻结（★A+B）；完整 BP/选区冻 **仍可见**；子集 ≠ 全集 | done | [copyhwbp-invertfreeze-batch.md](copyhwbp-invertfreeze-batch.md) · **手测 OK**（2026-12-13） |
| D139 | 复制 Mem 断点 + 删无分组行（★A+B）；完整 BP/组回收 **仍可见**；子集 ≠ 全集 | done | [copymembp-rmungrouped-batch.md](copymembp-rmungrouped-batch.md) · **手测 OK**（2026-12-13） |
| D140 | 断点分类统计 + 分组统计（★A+B）；完整仪表盘 **仍可见**；子集 ≠ 全集 | done | [bpstats-groupstats-batch.md](bpstats-groupstats-batch.md) · **手测 OK**（2026-12-13） |
| D141 | 复制有条件断点 + 复制无分组址（★A+B）；条件器/组树 **仍可见**；子集 ≠ 全集 | done | [copycondbp-copyungrouped-batch.md](copycondbp-copyungrouped-batch.md) · **手测 OK**（2026-12-13） |
| D142 | 条件断点统计 + 复制有组有备注址（★A+B）；仪表/复合过滤 **仍可见**；子集 ≠ 全集 | done | [condbpstats-copyboth-batch.md](condbpstats-copyboth-batch.md) · **手测 OK**（2026-12-13） |
| D143 | 复制无条件断点 + 复制无备注址（★A+B）；条件器/备注面板 **仍可见**；子集 ≠ 全集 | done | [copyuncondbp-copynodesc-batch.md](copyuncondbp-copynodesc-batch.md) · **手测 OK**（2026-12-13） |
| D144 | 仅有条件断点 + 仅无分组表（★A+B）；完整查询器 **仍可见**；子集 ≠ 全集 | done | [condonly-ungroupedonly-batch.md](condonly-ungroupedonly-batch.md) · **手测 OK**（2026-12-13） |
| D145 | 导出 Soft 断点 + 导出无备注行（★A+B）；按类型套件/备注列 **仍可见**；子集 ≠ 全集 | done | [exportsoftbp-exportnodesc-batch.md](exportsoftbp-exportnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D146 | 仅 Soft 断点 + 仅有备注表（★A+B）；完整类型/备注查询 **仍可见**；子集 ≠ 全集 | done | [softonly-desconly-batch.md](softonly-desconly-batch.md) · **手测 OK**（2026-12-13） |
| D147 | 导出 HW 断点 + 导出有组有备注行（★A+B）；按类型套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exporthwbp-exportboth-batch.md](exporthwbp-exportboth-batch.md) · **手测 OK**（2026-12-13） |
| D148 | 仅 HW 断点 + 仅有分组表（★A+B）；完整类型/组查询 **仍可见**；子集 ≠ 全集 | done | [hwonly-groupedonly-batch.md](hwonly-groupedonly-batch.md) · **手测 OK**（2026-12-13） |
| D149 | 导出 Mem 断点 + 仅未冻表（★A+B）；按类型套件/完整冻态查询 **仍可见**；子集 ≠ 全集 | done | [exportmembp-unfrozenonly-batch.md](exportmembp-unfrozenonly-batch.md) · **手测 OK**（2026-12-13） |
| D150 | 仅 Mem 断点 + 导出有组无备注行（★A+B）；完整类型/复合导出 **仍可见**；子集 ≠ 全集 | done | [memonly-exportgroupnodesc-batch.md](memonly-exportgroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D151 | 清除全部条件 + 仅无备注表（★A+B）；条件器/备注面板 **仍可见**；子集 ≠ 全集 | done | [clearcond-nodesconly-batch.md](clearcond-nodesconly-batch.md) · **手测 OK**（2026-12-13） |
| D152 | 导出无条件断点 + 导出无组有备注行（★A+B）；条件套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportuncond-exportungroupdesc-batch.md](exportuncond-exportungroupdesc-batch.md) · **手测 OK**（2026-12-13） |
| D153 | 导出有条件断点 + 导出无组无备注行（★A+B）；条件套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportcond-exportungroupnodesc-batch.md](exportcond-exportungroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D154 | 仅无条件断点 + 复制有组无备注址（★A+B）；完整条件查询/复合复制 **仍可见**；子集 ≠ 全集 | done | [uncondonly-copygroupnodesc-batch.md](uncondonly-copygroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D155 | 复制 Soft 断点址 + 复制无组有备注址（★A+B）；按类型管理器/复合复制 **仍可见**；子集 ≠ 全集 | done | [copysoftaddr-copyungroupdesc-batch.md](copysoftaddr-copyungroupdesc-batch.md) · **手测 OK**（2026-12-13） |
| D156 | 复制 HW 断点址 + 复制无组无备注址（★A+B）；按类型管理器/复合复制 **仍可见**；子集 ≠ 全集 | done | [copyhwaddr-copyungroupnodesc-batch.md](copyhwaddr-copyungroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D157 | 复制 Mem 断点址 + 复制冻且有组址（★A+B）；按类型管理器/复合复制 **仍可见**；子集 ≠ 全集 | done | [copymemaddr-copyfrozengroup-batch.md](copymemaddr-copyfrozengroup-batch.md) · **手测 OK**（2026-12-13） |
| D158 | 粘贴条件 + 仅指针基表（★A+B）；条件编辑器/孙项树 **仍可见**；子集 ≠ 全集 | done | [pastecond-ptronly-batch.md](pastecond-ptronly-batch.md) · **手测 OK**（2026-12-13） |
| D159 | 复制选中条件 + 复制冻且有备注址（★A+B）；条件编辑器/复合复制 **仍可见**；子集 ≠ 全集 | done | [copycond-copyfrozendesc-batch.md](copycond-copyfrozendesc-batch.md) · **手测 OK**（2026-12-13）· 断点钮 5 列矮网格 |
| D160 | 跳转选中断点 + 仅冻且有组表（★A+B）；完整跟跳/复合查询 **仍可见**；子集 ≠ 全集 | done | [gotobp-frozengrouponly-batch.md](gotobp-frozengrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D161 | 清除选中条件 + 复制未冻且有组址（★A+B）；条件编辑器/复合复制 **仍可见**；子集 ≠ 全集 | done | [clearselcond-copyunfrozengroup-batch.md](clearselcond-copyunfrozengroup-batch.md) · **手测 OK**（2026-12-13） |
| D162 | 导出 Soft 断点址 + 仅冻且有备注表（★A+B）；按类型管理器/复合查询 **仍可见**；子集 ≠ 全集 | done | [exportsoftaddr-frozendesconly-batch.md](exportsoftaddr-frozendesconly-batch.md) · **手测 OK**（2026-12-13） |
| D163 | 导出 HW 断点址 + 复制未冻且有备注址（★A+B）；按类型管理器/复合复制 **仍可见**；子集 ≠ 全集 | done | [exporthwaddr-copyunfrozendesc-batch.md](exporthwaddr-copyunfrozendesc-batch.md) · **手测 OK**（2026-12-13） |
| D164 | 导出 Mem 断点址 + 仅未冻且有组表（★A+B）；按类型管理器/复合查询 **仍可见**；子集 ≠ 全集 | done | [exportmemaddr-unfrozengrouponly-batch.md](exportmemaddr-unfrozengrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D165 | 复制选中断点址 + 仅未冻且有备注表（★A+B）；批量选址/复合查询 **仍可见**；子集 ≠ 全集 | done | [copyselbpaddr-unfrozendesconly-batch.md](copyselbpaddr-unfrozendesconly-batch.md) · **手测 OK**（2026-12-13） |
| D166 | 粘贴 HW 执行断 + 复制冻且有指针址（★A+B）；粘贴写断·Mem/复合复制 **仍可见**；子集 ≠ 全集 | done | [pastehwbp-copyfrozenptr-batch.md](pastehwbp-copyfrozenptr-batch.md) · **手测 OK**（2026-12-13） |
| D167 | 粘贴 HW 写断 + 仅冻且有指针表（★A+B）；可变 size·粘贴 Mem/复合查询 **仍可见**；子集 ≠ 全集 | done | [pastehwwrite-frozenptronly-batch.md](pastehwwrite-frozenptronly-batch.md) · **手测 OK**（2026-12-13） |
| D168 | 粘贴 Mem 写断 + 复制未冻且有指针址（★A+B）；粘贴读·执行 Mem/复合复制 **仍可见**；子集 ≠ 全集 | done | [pastememwrite-copyunfrozenptr-batch.md](pastememwrite-copyunfrozenptr-batch.md) · **手测 OK**（2026-12-13） |
| D169 | 粘贴 Mem 读断 + 仅未冻且有指针表（★A+B）；自定义长/复合查询 **仍可见**；子集 ≠ 全集 | done | [pastememread-unfrozenptronly-batch.md](pastememread-unfrozenptronly-batch.md) · **手测 OK**（2026-12-13） |
| D170 | 粘贴 Mem 执行断 + 复制有组且有指针址（★A+B）；自定义长/复合复制 **仍可见**；子集 ≠ 全集 | done | [pastememexec-copygroupptr-batch.md](pastememexec-copygroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D171 | 清空 Soft 断点 + 仅有组且有指针表（★A+B）；按类型管理器/复合查询 **仍可见**；子集 ≠ 全集 | done | [clearsoftbp-groupptronly-batch.md](clearsoftbp-groupptronly-batch.md) · **手测 OK**（2026-12-13） |
| D172 | 清空 HW 断点 + 复制备注且有指针址（★A+B）；按类型管理器/复合复制 **仍可见**；子集 ≠ 全集 | done | [clearhwbp-copydescptr-batch.md](clearhwbp-copydescptr-batch.md) · **手测 OK**（2026-12-13） |
| D173 | 清空 Mem 断点 + 仅有备注且有指针表（★A+B）；按类型管理器/复合查询 **仍可见**；子集 ≠ 全集 | done | [clearmembp-descptronly-batch.md](clearmembp-descptronly-batch.md) · **手测 OK**（2026-12-13） |
| D174 | 清除 Soft 条件 + 复制无组且有指针址（★A+B）；按类型条件器/复合复制 **仍可见**；子集 ≠ 全集 | done | [clearsoftcond-copyungroupptr-batch.md](clearsoftcond-copyungroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D175 | 清除 HW 条件 + 仅无组且有指针表（★A+B）；按类型条件器/复合查询 **仍可见**；子集 ≠ 全集 | done | [clearhwcond-ungroupptronly-batch.md](clearhwcond-ungroupptronly-batch.md) · **手测 OK**（2026-12-13） |
| D176 | 清除 Mem 条件 + 导出有组且有指针行（★A+B）；按类型条件器/复合导出 **仍可见**；子集 ≠ 全集 | done | [clearmemcond-exportgroupptr-batch.md](clearmemcond-exportgroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D177 | 复制 Soft 有条件断点址 + 导出无组且有指针行（★A+B）；按类型条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copysoftcondaddr-exportungroupptr-batch.md](copysoftcondaddr-exportungroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D178 | 复制 HW 有条件断点址 + 导出有备注且有指针行（★A+B）；按类型条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copyhwcondaddr-exportdescptr-batch.md](copyhwcondaddr-exportdescptr-batch.md) · **手测 OK**（2026-12-13） |
| D179 | 复制 Mem 有条件断点址 + 导出冻且有指针行（★A+B）；按类型条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copymemcondaddr-exportfrozenptr-batch.md](copymemcondaddr-exportfrozenptr-batch.md) · **手测 OK**（2026-12-13） |
| D180 | 复制 Soft 无条件断点址 + 导出未冻且有指针行（★A+B）；按类型无条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copysoftuncondaddr-exportunfrozenptr-batch.md](copysoftuncondaddr-exportunfrozenptr-batch.md) · **手测 OK**（2026-12-13） |
| D181 | 复制 HW 无条件断点址 + 导出冻且有组行（★A+B）；按类型无条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copyhwuncondaddr-exportfrozengroup-batch.md](copyhwuncondaddr-exportfrozengroup-batch.md) · **手测 OK**（2026-12-13） |
| D182 | 复制 Mem 无条件断点址 + 导出冻且有备注行（★A+B）；按类型无条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copymemuncondaddr-exportfrozendesc-batch.md](copymemuncondaddr-exportfrozendesc-batch.md) · **手测 OK**（2026-12-13） |
| D183 | 导出 Soft 无条件断点址 + 导出未冻且有组行（★A+B）；按类型无条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportsoftuncondaddr-exportunfrozengroup-batch.md](exportsoftuncondaddr-exportunfrozengroup-batch.md) · **手测 OK**（2026-12-13） |
| D184 | 导出 HW 无条件断点址 + 导出未冻且有备注行（★A+B）；按类型无条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exporthwuncondaddr-exportunfrozendesc-batch.md](exporthwuncondaddr-exportunfrozendesc-batch.md) · **手测 OK**（2026-12-13） |
| D185 | 导出 Mem 无条件断点址 + 导出未冻且无组行（★A+B）；按类型无条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportmemuncondaddr-exportunfrozenungroup-batch.md](exportmemuncondaddr-exportunfrozenungroup-batch.md) · **手测 OK**（2026-12-13） |
| D186 | 导出 Soft 有条件断点址 + 导出冻且无组行（★A+B）；按类型条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportsoftcondaddr-exportfrozenungroup-batch.md](exportsoftcondaddr-exportfrozenungroup-batch.md) · **手测 OK**（2026-12-13） |
| D187 | 导出 HW 有条件断点址 + 导出未冻且无备注行（★A+B）；按类型条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exporthwcondaddr-exportunfrozennodesc-batch.md](exporthwcondaddr-exportunfrozennodesc-batch.md) · **手测 OK**（2026-12-13） |
| D188 | 导出 Mem 有条件断点址 + 导出冻且无备注行（★A+B）；按类型条件址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportmemcondaddr-exportfrozennodesc-batch.md](exportmemcondaddr-exportfrozennodesc-batch.md) · **手测 OK**（2026-12-13） |
| D189 | 导出 Soft 有条件断点行 + 复制未冻且无备注址（★A+B）；按类型条件行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [exportsoftcondrows-copyunfrozennodescaddr-batch.md](exportsoftcondrows-copyunfrozennodescaddr-batch.md) · **手测 OK**（2026-12-13） |
| D190 | 导出 HW 有条件断点行 + 复制冻且无备注址（★A+B）；按类型条件行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [exporthwcondrows-copyfrozennodescaddr-batch.md](exporthwcondrows-copyfrozennodescaddr-batch.md) · **手测 OK**（2026-12-13） |
| D191 | 导出 Mem 有条件断点行 + 复制未冻且无组址（★A+B）；按类型条件行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [exportmemcondrows-copyunfrozenungroupaddr-batch.md](exportmemcondrows-copyunfrozenungroupaddr-batch.md) · **手测 OK**（2026-12-13） |
| D192 | 导出 Soft 无条件断点行 + 复制冻且无组址（★A+B）；按类型无条件行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [exportsoftuncondrows-copyfrozenungroupaddr-batch.md](exportsoftuncondrows-copyfrozenungroupaddr-batch.md) · **手测 OK**（2026-12-13） |
| D193 | 导出 HW 无条件断点行 + 导出未冻且无指针行（★A+B）；按类型无条件行套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exporthwuncondrows-exportunfrozennoptr-batch.md](exporthwuncondrows-exportunfrozennoptr-batch.md) · **手测 OK**（2026-12-13） |
| D194 | 导出 Mem 无条件断点行 + 导出冻且无指针行（★A+B）；按类型无条件行套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportmemuncondrows-exportfrozennoptr-batch.md](exportmemuncondrows-exportfrozennoptr-batch.md) · **手测 OK**（2026-12-13） |
| D195 | 复制 Soft 无条件断点行 + 复制未冻且无指针址（★A+B）；按类型无条件行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [copysoftuncondrows-copyunfrozennoptraddr-batch.md](copysoftuncondrows-copyunfrozennoptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D196 | 复制 HW 无条件断点行 + 复制冻且无指针址（★A+B）；按类型无条件行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [copyhwuncondrows-copyfrozennoptraddr-batch.md](copyhwuncondrows-copyfrozennoptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D197 | 复制 Mem 无条件断点行 + 仅未冻且无指针（★A+B）；按类型无条件行套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [copymemuncondrows-unfrozennoptronly-batch.md](copymemuncondrows-unfrozennoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D198 | 复制 Soft 有条件断点行 + 仅冻且无指针（★A+B）；按类型条件行套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [copysoftcondrows-frozennoptronly-batch.md](copysoftcondrows-frozennoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D199 | 复制 HW 有条件断点行 + 仅无组且无指针（★A+B）；按类型条件行套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [copyhwcondrows-ungroupnoptronly-batch.md](copyhwcondrows-ungroupnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D200 | 复制 Mem 有条件断点行 + 仅有组且无指针（★A+B）；按类型条件行套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [copymemcondrows-groupnoptronly-batch.md](copymemcondrows-groupnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D201 | 导出 Soft 断点条件 + 仅有备注且无指针（★A+B）；按类型条件表达式套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [exportsoftcondexpr-descnoptronly-batch.md](exportsoftcondexpr-descnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D202 | 导出 HW 断点条件 + 仅无备注且无指针（★A+B）；按类型条件表达式套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [exporthwcondexpr-nodescnoptronly-batch.md](exporthwcondexpr-nodescnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D203 | 导出 Mem 断点条件 + 导出有备注且无指针行（★A+B）；按类型条件表达式套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [exportmemcondexpr-exportdescnoptr-batch.md](exportmemcondexpr-exportdescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D204 | 复制 Soft 断点条件 + 导出无备注且无指针行（★A+B）；按类型条件表达式套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copysoftcondexpr-exportnodescnoptr-batch.md](copysoftcondexpr-exportnodescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D205 | 复制 HW 断点条件 + 复制备注且无指针址（★A+B）；按类型条件表达式套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [copyhwcondexpr-copydescnoptraddr-batch.md](copyhwcondexpr-copydescnoptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D206 | 复制 Mem 断点条件 + 复制无备注且无指针址（★A+B）；按类型条件表达式套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [copymemcondexpr-copynodescnoptraddr-batch.md](copymemcondexpr-copynodescnoptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D207 | Soft 条件统计 + 导出无组且无指针行（★A+B）；按类型条件统计套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [softcondstats-exportungroupnoptr-batch.md](softcondstats-exportungroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D208 | HW 条件统计 + 导出有组且无指针行（★A+B）；按类型条件统计套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [hwcondstats-exportgroupnoptr-batch.md](hwcondstats-exportgroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D209 | Mem 条件统计 + 复制无组且无指针址（★A+B）；按类型条件统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memcondstats-copyungroupnoptraddr-batch.md](memcondstats-copyungroupnoptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D210 | 导出 Soft 条件带址 + 复制有组且无指针址（★A+B）；按类型条件带址套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [exportsoftcondaddrpair-copygroupnoptraddr-batch.md](exportsoftcondaddrpair-copygroupnoptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D211 | 导出 HW 条件带址 + 仅无备注且有指针（★A+B）；按类型条件带址套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [exporthwcondaddrpair-nodescptronly-batch.md](exporthwcondaddrpair-nodescptronly-batch.md) · **手测 OK**（2026-12-13） |
| D212 | 导出 Mem 条件带址 + 复制无备注且有指针址（★A+B）；按类型条件带址套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [exportmemcondaddrpair-copynodescptraddr-batch.md](exportmemcondaddrpair-copynodescptraddr-batch.md) · **手测 OK**（2026-12-13） |
| D213 | 复制 Soft 条件带址 + 导出无备注且有指针行（★A+B）；按类型条件带址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [copysoftcondaddrpair-exportnodescptr-batch.md](copysoftcondaddrpair-exportnodescptr-batch.md) · **手测 OK**（2026-12-13） |
| D214 | 复制 HW 条件带址 + 仅冻且无备注（★A+B）；按类型条件带址套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [copyhwcondaddrpair-frozennodesconly-batch.md](copyhwcondaddrpair-frozennodesconly-batch.md) · **手测 OK**（2026-12-13） |
| D215 | 复制 Mem 条件带址 + 仅未冻且无备注（★A+B）；按类型条件带址套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [copymemcondaddrpair-unfrozennodesconly-batch.md](copymemcondaddrpair-unfrozennodesconly-batch.md) · **手测 OK**（2026-12-13） |
| D216 | 粘贴 Soft 条件带址 + 仅冻且无组（★A+B）；按类型条件带址粘贴套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [pastesoftcondaddrpair-frozenungrouponly-batch.md](pastesoftcondaddrpair-frozenungrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D217 | 粘贴 HW 条件带址 + 仅未冻且无组（★A+B）；按类型条件带址粘贴套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [pastehwcondaddrpair-unfrozenungrouponly-batch.md](pastehwcondaddrpair-unfrozenungrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D218 | 粘贴 Mem 条件带址 + 仅有备注且有组（★A+B）；按类型条件带址粘贴套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [pastememcondaddrpair-descgrouponly-batch.md](pastememcondaddrpair-descgrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D219 | 粘贴并建 Soft 条件带址 + 仅无备注且有组（★A+B）；按类型条件带址粘贴套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [pastesoftcondaddrpaircreate-nodescgrouponly-batch.md](pastesoftcondaddrpaircreate-nodescgrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D220 | 粘贴并建 HW 条件带址 + 仅有备注且无组（★A+B）；按类型条件带址粘贴套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [pastehwcondaddrpaircreate-descungrouponly-batch.md](pastehwcondaddrpaircreate-descungrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D221 | 粘贴并建 Mem 条件带址 + 仅无备注且无组（★A+B）；按类型条件带址粘贴套件/复合筛选 **仍可见**；子集 ≠ 全集 | done | [pastememcondaddrpaircreate-nodescungrouponly-batch.md](pastememcondaddrpaircreate-nodescungrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D222 | 清除 Soft 条件带址 + 复制无备注且无组行（★A+B）；按类型条件清除套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [clearsoftcondaddrpair-copyungroupnodescrows-batch.md](clearsoftcondaddrpair-copyungroupnodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D223 | 清除 HW 条件带址 + 复制有备注且无组行（★A+B）；按类型条件清除套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [clearhwcondaddrpair-copyungroupdescrows-batch.md](clearhwcondaddrpair-copyungroupdescrows-batch.md) · **手测 OK**（2026-12-13） |
| D224 | 清除 Mem 条件带址 + 复制无备注且有组行（★A+B）；按类型条件清除套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [clearmemcondaddrpair-copygroupnodescrows-batch.md](clearmemcondaddrpair-copygroupnodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D225 | Soft 条件带址统计 + 复制有备注且有组行（★A+B）；按类型条件带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softcondaddrstats-copygroupdescrows-batch.md](softcondaddrstats-copygroupdescrows-batch.md) · **手测 OK**（2026-12-13） |
| D226 | HW 条件带址统计 + 复制冻且无备注行（★A+B）；按类型条件带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwcondaddrstats-copyfrozennodescrows-batch.md](hwcondaddrstats-copyfrozennodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D227 | Mem 条件带址统计 + 复制未冻且无备注行（★A+B）；按类型条件带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memcondaddrstats-copyunfrozennodescrows-batch.md](memcondaddrstats-copyunfrozennodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D228 | Soft 无条件带址统计 + 复制冻且有备注行（★A+B）；按类型无条件带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softuncondaddrstats-copyfrozendescrows-batch.md](softuncondaddrstats-copyfrozendescrows-batch.md) · **手测 OK**（2026-12-13） |
| D229 | HW 无条件带址统计 + 复制未冻且有备注行（★A+B）；按类型无条件带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwuncondaddrstats-copyunfrozendescrows-batch.md](hwuncondaddrstats-copyunfrozendescrows-batch.md) · **手测 OK**（2026-12-13） |
| D230 | Mem 无条件带址统计 + 复制冻且有组行（★A+B）；按类型无条件带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memuncondaddrstats-copyfrozengrouprows-batch.md](memuncondaddrstats-copyfrozengrouprows-batch.md) · **手测 OK**（2026-12-13） |
| D231 | Soft 带址统计 + 复制未冻且有组行（★A+B）；按类型带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softaddrstats-copyunfrozengrouprows-batch.md](softaddrstats-copyunfrozengrouprows-batch.md) · **手测 OK**（2026-12-13） |
| D232 | HW 带址统计 + 复制冻且无组行（★A+B）；按类型带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwaddrstats-copyfrozenungrouprows-batch.md](hwaddrstats-copyfrozenungrouprows-batch.md) · **手测 OK**（2026-12-13） |
| D233 | Mem 带址统计 + 复制未冻且无组行（★A+B）；按类型带址统计套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memaddrstats-copyunfrozenungrouprows-batch.md](memaddrstats-copyunfrozenungrouprows-batch.md) · **手测 OK**（2026-12-13） |
| D234 | Soft 复制有址断点行 + 复制冻且有指针行（★A+B）；按类型有址行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softwithaddrrows-copyfrozenptrrows-batch.md](softwithaddrrows-copyfrozenptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D235 | HW 复制有址断点行 + 复制未冻且有指针行（★A+B）；按类型有址行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwwithaddrrows-copyunfrozenptrrows-batch.md](hwwithaddrrows-copyunfrozenptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D236 | Mem 复制有址断点行 + 复制有组且有指针行（★A+B）；按类型有址行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memwithaddrrows-copygroupptrrows-batch.md](memwithaddrrows-copygroupptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D237 | Soft 复制无址断点行 + 复制无组且有指针行（★A+B）；按类型无址行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softnoaddrrows-copyungroupptrrows-batch.md](softnoaddrrows-copyungroupptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D238 | HW 复制无址断点行 + 复制有备注且有指针行（★A+B）；按类型无址行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwnoaddrrows-copydescptrrows-batch.md](hwnoaddrrows-copydescptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D239 | Mem 复制无址断点行 + 复制无备注且有指针行（★A+B）；按类型无址行套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memnoaddrrows-copynodescptrrows-batch.md](memnoaddrrows-copynodescptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D240 | Soft 导出有址断点行 + 复制冻且无指针行（★A+B）；按类型有址导出套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softexportwithaddr-copyfrozennoptrrows-batch.md](softexportwithaddr-copyfrozennoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D241 | HW 导出有址断点行 + 复制未冻且无指针行（★A+B）；按类型有址导出套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwexportwithaddr-copyunfrozennoptrrows-batch.md](hwexportwithaddr-copyunfrozennoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D242 | Mem 导出有址断点行 + 复制有组且无指针行（★A+B）；按类型有址导出套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memexportwithaddr-copygroupnoptrrows-batch.md](memexportwithaddr-copygroupnoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D243 | Soft 导出无址断点行 + 复制无组且无指针行（★A+B）；按类型无址导出套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softexportnoaddr-copyungroupnoptrrows-batch.md](softexportnoaddr-copyungroupnoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D244 | HW 导出无址断点行 + 复制有备注且无指针行（★A+B）；按类型无址导出套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwexportnoaddr-copydescnoptrrows-batch.md](hwexportnoaddr-copydescnoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D245 | Mem 导出无址断点行 + 复制无备注且无指针行（★A+B）；按类型无址导出套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memexportnoaddr-copynodescnoptrrows-batch.md](memexportnoaddr-copynodescnoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D246 | Soft 粘贴多址 + 复制无指针行（★A+B）；按类型多址粘贴套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [softpastemulti-copynoptrrows-batch.md](softpastemulti-copynoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D247 | HW 粘贴多址 + 复制有指针行（★A+B）；按类型多址粘贴套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwpastemulti-copyptrrows-batch.md](hwpastemulti-copyptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D248 | Mem 粘贴多址 + 导出无指针行（★A+B）；按类型多址粘贴套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [mempastemulti-exportnoptrrows-batch.md](mempastemulti-exportnoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D249 | HW-W 粘贴多址 + 导出有指针行（★A+B）；按类型多址粘贴套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [hwwritepastemulti-exportptrrows-batch.md](hwwritepastemulti-exportptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D250 | Mem-R 粘贴多址 + 导出有指针址（★A+B）；按类型多址粘贴套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [memreadpastemulti-exportptraddrs-batch.md](memreadpastemulti-exportptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D251 | Mem-X 粘贴多址 + 复制有指针址（★A+B）；按类型多址粘贴套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [memexecpastemulti-copyptraddrs-batch.md](memexecpastemulti-copyptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D252 | Soft 清除多址 + 导出无指针址（★A+B）；按类型清除套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [softclearmulti-exportnoptraddrs-batch.md](softclearmulti-exportnoptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D253 | HW 清除多址 + 复制无指针址（★A+B）；按类型清除套件/复合复制 **仍可见**；子集 ≠ 全集 | done | [hwclearmulti-copynoptraddrs-batch.md](hwclearmulti-copynoptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D254 | Mem 清除多址 + 仅无指针（★A+B）；按类型清除套件/复合滤 **仍可见**；子集 ≠ 全集 | done | [memclearmulti-noptronly-batch.md](memclearmulti-noptronly-batch.md) · **手测 OK**（2026-12-13） |
| D255 | HW-W 清除多址 + 删除有指针行（★A+B）；按类型清除套件/复合删行 **仍可见**；子集 ≠ 全集 | done | [hwwriteclearmulti-rmptrrows-batch.md](hwwriteclearmulti-rmptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D256 | Mem-R 清除多址 + 删除无指针行（★A+B）；按类型清除套件/复合删行 **仍可见**；子集 ≠ 全集 | done | [memreadclearmulti-rmnoptrrows-batch.md](memreadclearmulti-rmnoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D257 | Mem-X 清除多址 + 清除指针标记（★A+B）；按类型清除套件/复合指针批处理 **仍可见**；子集 ≠ 全集 | done | [memexecclearmulti-clearptrmarks-batch.md](memexecclearmulti-clearptrmarks-batch.md) · **手测 OK**（2026-12-13） |
| D258 | Soft 按址复制行 + 全部标指针（★A+B）；按类型按址套件/复合指针批处理 **仍可见**；子集 ≠ 全集 | done | [softcopybymulti-setallptr-batch.md](softcopybymulti-setallptr-batch.md) · **手测 OK**（2026-12-13） |
| D259 | HW 按址复制行 + 全部取消指针（★A+B）；按类型按址套件/复合指针批处理 **仍可见**；子集 ≠ 全集 | done | [hwcopybymulti-clearallptr-batch.md](hwcopybymulti-clearallptr-batch.md) · **手测 OK**（2026-12-13） |
| D260 | Mem 按址复制行 + 指针统计（★A+B）；按类型按址套件/复合统计 **仍可见**；子集 ≠ 全集 | done | [memcopybymulti-ptrstats-batch.md](memcopybymulti-ptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D261 | Soft 按址导出行 + 导出全部有效址（★A+B）；按类型按址套件/复合导出 **仍可见**；子集 ≠ 全集 | done | [softexportbymulti-exportalladdrs-batch.md](softexportbymulti-exportalladdrs-batch.md) · **手测 OK**（2026-12-13） |
| D262 | HW 按址导出行 + 冻全部有指针（★A+B）；按类型按址套件/复合冻批 **仍可见**；子集 ≠ 全集 | done | [hwexportbymulti-freezeptr-batch.md](hwexportbymulti-freezeptr-batch.md) · **手测 OK**（2026-12-13） |
| D263 | Mem 按址导出行 + 解冻全部有指针（★A+B）；按类型按址套件/复合冻批 **仍可见**；子集 ≠ 全集 | done | [memexportbymulti-unfreezeptr-batch.md](memexportbymulti-unfreezeptr-batch.md) · **手测 OK**（2026-12-13） |
| D264 | Soft 按址统计 + 冻全部无指针（★A+B）；按类型按址套件/复合冻批 **仍可见**；子集 ≠ 全集 | done | [softstatbymulti-freezenoptr-batch.md](softstatbymulti-freezenoptr-batch.md) · **手测 OK**（2026-12-13） |
| D265 | HW-W 按址复制行 + 解冻全部无指针（★A+B）；按类型按址套件/复合冻批 **仍可见**；子集 ≠ 全集 | done | [hwwritecopybymulti-unfreezenoptr-batch.md](hwwritecopybymulti-unfreezenoptr-batch.md) · **手测 OK**（2026-12-13） |
| D266 | Mem-R 按址复制行 + 指针标记取反（★A+B）；按类型按址套件/复合指针批处理 **仍可见**；子集 ≠ 全集 | done | [memreadcopybymulti-invertptr-batch.md](memreadcopybymulti-invertptr-batch.md) · **手测 OK**（2026-12-13） |
| D267 | Mem-X 按址复制行 + 清除有指针备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopybymulti-cleardescptr-batch.md](memexeccopybymulti-cleardescptr-batch.md) · **手测 OK**（2026-12-13） |
| D268 | Soft 按址复制址 + 清除无指针备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyaddrbymulti-cleardescnoptr-batch.md](softcopyaddrbymulti-cleardescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D269 | HW 按址复制址 + 清除有指针分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyaddrbymulti-cleargroupptr-batch.md](hwcopyaddrbymulti-cleargroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D270 | Mem 按址复制址 + 清除无指针分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyaddrbymulti-cleargroupnoptr-batch.md](memcopyaddrbymulti-cleargroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D271 | Soft 按址导出址 + 有指针备注统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportaddrbymulti-descptrstats-batch.md](softexportaddrbymulti-descptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D272 | HW 按址导出址 + 无指针备注统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportaddrbymulti-descnoptrstats-batch.md](hwexportaddrbymulti-descnoptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D273 | Mem 按址导出址 + 有指针分组统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportaddrbymulti-groupptrstats-batch.md](memexportaddrbymulti-groupptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D274 | HW-W 按址导出行 + 无指针分组统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportbymulti-groupnoptrstats-batch.md](hwwriteexportbymulti-groupnoptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D275 | Mem-R 按址导出行 + 冻有备注有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportbymulti-freezedescptr-batch.md](memreadexportbymulti-freezedescptr-batch.md) · **手测 OK**（2026-12-13） |
| D276 | Mem-X 按址导出行 + 解冻有备注有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportbymulti-unfreezedescptr-batch.md](memexecexportbymulti-unfreezedescptr-batch.md) · **手测 OK**（2026-12-13） |
| D277 | HW-W 按址统计 + 冻无备注无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritestatbymulti-freezenodescnoptr-batch.md](hwwritestatbymulti-freezenodescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D278 | Mem-R 按址统计 + 解冻无备注无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadstatbymulti-unfreezenodescnoptr-batch.md](memreadstatbymulti-unfreezenodescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D279 | Mem-X 按址统计 + 冻有组有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecstatbymulti-freezegroupptr-batch.md](memexecstatbymulti-freezegroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D280 | HW-W 按址复制址 + 解冻有组有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyaddrbymulti-unfreezegroupptr-batch.md](hwwritecopyaddrbymulti-unfreezegroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D281 | Mem-R 按址复制址 + 冻无组无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyaddrbymulti-freezeungroupnoptr-batch.md](memreadcopyaddrbymulti-freezeungroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D282 | Mem-X 按址复制址 + 解冻无组无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyaddrbymulti-unfreezeungroupnoptr-batch.md](memexeccopyaddrbymulti-unfreezeungroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D283 | Soft 按址复制有条件行 + 有指针统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondbymulti-setdescallptr-batch.md](softcopycondbymulti-setdescallptr-batch.md) · **手测 OK**（2026-12-13） |
| D284 | HW 按址复制有条件行 + 无指针清空备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondbymulti-cleardescallnoptr-batch.md](hwcopycondbymulti-cleardescallnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D285 | Mem 按址复制有条件行 + 导出有指针有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondbymulti-exportptrdescaddrs-batch.md](memcopycondbymulti-exportptrdescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D286 | Soft 按址导出有条件行 + 导出无指针无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondbymulti-exportnoptrnodescaddrs-batch.md](softexportcondbymulti-exportnoptrnodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D287 | HW 按址导出有条件行 + 导出有指针无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondbymulti-exportptrnodescaddrs-batch.md](hwexportcondbymulti-exportptrnodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D288 | Mem 按址导出有条件行 + 导出无指针有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondbymulti-exportnoptrdescaddrs-batch.md](memexportcondbymulti-exportnoptrdescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D289 | HW-W 按址复制有条件行 + 导出有指针有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondbymulti-exportptrgroupaddrs-batch.md](hwwritecopycondbymulti-exportptrgroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D290 | Mem-R 按址复制有条件行 + 导出有指针无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopycondbymulti-exportptrungroupaddrs-batch.md](memreadcopycondbymulti-exportptrungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D291 | Mem-X 按址复制有条件行 + 导出无指针有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopycondbymulti-exportnoptrgroupaddrs-batch.md](memexeccopycondbymulti-exportnoptrgroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D292 | Soft 按址复制无条件行 + 导出无指针无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondbymulti-exportnoptrungroupaddrs-batch.md](softcopyuncondbymulti-exportnoptrungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D293 | HW 按址复制无条件行 + 有指针统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondbymulti-setgroupallptr-batch.md](hwcopyuncondbymulti-setgroupallptr-batch.md) · **手测 OK**（2026-12-13） |
| D294 | Mem 按址复制无条件行 + 无指针统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondbymulti-setgroupallnoptr-batch.md](memcopyuncondbymulti-setgroupallnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D295 | Soft 按址导出无条件行 + 冻有备注无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondbymulti-freezedescnoptr-batch.md](softexportuncondbymulti-freezedescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D296 | HW 按址导出无条件行 + 解冻有备注无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportuncondbymulti-unfreezedescnoptr-batch.md](hwexportuncondbymulti-unfreezedescnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D297 | Mem 按址导出无条件行 + 冻无备注有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportuncondbymulti-freezenodescptr-batch.md](memexportuncondbymulti-freezenodescptr-batch.md) · **手测 OK**（2026-12-13） |
| D298 | Soft 按址统计有条件 + 解冻无备注有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatcondbymulti-unfreezenodescptr-batch.md](softstatcondbymulti-unfreezenodescptr-batch.md) · **手测 OK**（2026-12-13） |
| D299 | HW 按址统计有条件 + 冻无组有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwstatcondbymulti-freezeungroupptr-batch.md](hwstatcondbymulti-freezeungroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D300 | Mem 按址统计有条件 + 解冻无组有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memstatcondbymulti-unfreezeungroupptr-batch.md](memstatcondbymulti-unfreezeungroupptr-batch.md) · **手测 OK**（2026-12-13） |
| D301 | Soft 按址统计无条件 + 冻有组无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatuncondbymulti-freezegroupnoptr-batch.md](softstatuncondbymulti-freezegroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D302 | HW-W 按址导出有条件行 + 解冻有组无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportcondbymulti-unfreezegroupnoptr-batch.md](hwwriteexportcondbymulti-unfreezegroupnoptr-batch.md) · **手测 OK**（2026-12-13） |
| D303 | Mem-R 按址导出有条件行 + 复制有指针无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportcondbymulti-copyptrnodescaddrs-batch.md](memreadexportcondbymulti-copyptrnodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D304 | Mem-X 按址导出有条件行 + 复制无指针有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportcondbymulti-copynoptrdescaddrs-batch.md](memexecexportcondbymulti-copynoptrdescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D305 | HW-W 按址复制无条件行 + 复制有指针有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyuncondbymulti-copyptrgroupaddrs-batch.md](hwwritecopyuncondbymulti-copyptrgroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D306 | Mem-R 按址复制无条件行 + 复制无指针无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyuncondbymulti-copynoptrungroupaddrs-batch.md](memreadcopyuncondbymulti-copynoptrungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D307 | Mem-X 按址复制无条件行 + 复制有指针无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyuncondbymulti-copyptrungroupaddrs-batch.md](memexeccopyuncondbymulti-copyptrungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D308 | Soft 按址复制有条件址 + 复制无指针有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondaddrbymulti-copynoptrgroupaddrs-batch.md](softcopycondaddrbymulti-copynoptrgroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D309 | HW 按址复制有条件址 + 有指针无备注统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondaddrbymulti-ptrnodescstats-batch.md](hwcopycondaddrbymulti-ptrnodescstats-batch.md) · **手测 OK**（2026-12-13） |
| D310 | Mem 按址复制有条件址 + 无指针有备注统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondaddrbymulti-noptrdescstats-batch.md](memcopycondaddrbymulti-noptrdescstats-batch.md) · **手测 OK**（2026-12-13） |
| D311 | Soft 按址导出有条件址 + 有指针无组统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondaddrbymulti-ptrungroupstats-batch.md](softexportcondaddrbymulti-ptrungroupstats-batch.md) · **手测 OK**（2026-12-13） |
| D312 | 断点组菜单 + 地址表组菜单（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [uigroupmenus-debugscan-batch.md](uigroupmenus-debugscan-batch.md) · **手测 OK**（2026-12-13） |
| D313 | HW 按址导出有条件址 + 无指针有组统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondaddrbymulti-groupnoptrstats-batch.md](hwexportcondaddrbymulti-groupnoptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D314 | Mem 按址导出有条件址 + 无指针无组统计（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondaddrbymulti-ungroupnoptrstats-batch.md](memexportcondaddrbymulti-ungroupnoptrstats-batch.md) · **手测 OK**（2026-12-13） |
| D315 | Soft 按址复制无条件址 + 导出有组有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondaddrbymulti-exportgroupdescaddrs-batch.md](softcopyuncondaddrbymulti-exportgroupdescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D316 | HW 按址复制无条件址 + 导出无组无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondaddrbymulti-exportungroupnodescaddrs-batch.md](hwcopyuncondaddrbymulti-exportungroupnodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D317 | Mem 按址复制无条件址 + 复制有组无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondaddrbymulti-copygroupnodescaddrs-batch.md](memcopyuncondaddrbymulti-copygroupnodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D318 | Soft 按址导出无条件址 + 复制无组有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondaddrbymulti-copyungroupdescaddrs-batch.md](softexportuncondaddrbymulti-copyungroupdescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D319 | HW 按址导出无条件址 + 冻有组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportuncondaddrbymulti-freezegroupdesc-batch.md](hwexportuncondaddrbymulti-freezegroupdesc-batch.md) · **手测 OK**（2026-12-13） |
| D320 | Mem 按址导出无条件址 + 解冻有组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportuncondaddrbymulti-unfreezegroupdesc-batch.md](memexportuncondaddrbymulti-unfreezegroupdesc-batch.md) · **手测 OK**（2026-12-13） |
| D321 | Soft 按址统计无条件址 + 冻无组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatuncondaddrbymulti-freezeungroupnodesc-batch.md](softstatuncondaddrbymulti-freezeungroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D322 | HW 按址统计无条件址 + 解冻无组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwstatuncondaddrbymulti-unfreezeungroupnodesc-batch.md](hwstatuncondaddrbymulti-unfreezeungroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D323 | Mem 按址统计无条件址 + 冻无组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memstatuncondaddrbymulti-freezeungroupdesc-batch.md](memstatuncondaddrbymulti-freezeungroupdesc-batch.md) · **手测 OK**（2026-12-13） |
| D324 | HW-W 按址统计有条件 + 解冻无组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritestatcondbymulti-unfreezeungroupdesc-batch.md](hwwritestatcondbymulti-unfreezeungroupdesc-batch.md) · **手测 OK**（2026-12-13） |
| D325 | Mem-R 按址统计有条件 + 冻有组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadstatcondbymulti-freezegroupnodesc-batch.md](memreadstatcondbymulti-freezegroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D326 | Mem-X 按址统计有条件 + 解冻有组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecstatcondbymulti-unfreezegroupnodesc-batch.md](memexecstatcondbymulti-unfreezegroupnodesc-batch.md) · **手测 OK**（2026-12-13） |
| D327 | HW-W 按址统计无条件 + 导出冻且有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritestatuncondbymulti-exportfrozengroupaddrs-batch.md](hwwritestatuncondbymulti-exportfrozengroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D328 | Mem-R 按址统计无条件 + 导出冻且无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadstatuncondbymulti-exportfrozennodescaddrs-batch.md](memreadstatuncondbymulti-exportfrozennodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D329 | Mem-X 按址统计无条件 + 导出未冻有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecstatuncondbymulti-exportunfrozendescaddrs-batch.md](memexecstatuncondbymulti-exportunfrozendescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D330 | Soft 按址统计有条件址 + 复制冻且有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondaddrbymulti-copyfrozengroupaddrs-batch.md](softcountcondaddrbymulti-copyfrozengroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D331 | HW 按址统计有条件址 + 复制冻且无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountcondaddrbymulti-copyfrozennodescaddrs-batch.md](hwcountcondaddrbymulti-copyfrozennodescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D332 | Mem 按址统计有条件址 + 复制未冻有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountcondaddrbymulti-copyunfrozendescaddrs-batch.md](memcountcondaddrbymulti-copyunfrozendescaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D333 | HW-W 按址复制有条件址 + 导出未冻无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondaddrbymulti-exportunfrozenungroupaddrs-batch.md](hwwritecopycondaddrbymulti-exportunfrozenungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D334 | Mem-R 按址复制有条件址 + 导出冻且无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopycondaddrbymulti-exportfrozenungroupaddrs-batch.md](memreadcopycondaddrbymulti-exportfrozenungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D335 | Mem-X 按址复制有条件址 + 复制未冻无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopycondaddrbymulti-copyunfrozenungroupaddrs-batch.md](memexeccopycondaddrbymulti-copyunfrozenungroupaddrs-batch.md) · **手测 OK**（2026-12-13） |
| D336 | Soft 按址导出有条件行对 + 复制冻且有组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondaddrpairbymulti-copyfrozengrouprows-batch.md](softexportcondaddrpairbymulti-copyfrozengrouprows-batch.md) · **手测 OK**（2026-12-13） |
| D337 | HW 按址导出有条件行对 + 复制冻且无备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondaddrpairbymulti-copyfrozennodescrows-batch.md](hwexportcondaddrpairbymulti-copyfrozennodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D338 | Mem 按址导出有条件行对 + 复制未冻有备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondaddrpairbymulti-copyunfrozendescrows-batch.md](memexportcondaddrpairbymulti-copyunfrozendescrows-batch.md) · **手测 OK**（2026-12-13） |
| D339 | Soft 按址复制有条件行对 + 导出未冻无组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondaddrpairbymulti-exportunfrozenungrouprows-batch.md](softcopycondaddrpairbymulti-exportunfrozenungrouprows-batch.md) · **手测 OK**（2026-12-13） |
| D340 | HW 按址复制有条件行对 + 仅无备注有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondaddrpairbymulti-nodescptronly-batch.md](hwcopycondaddrpairbymulti-nodescptronly-batch.md) · **手测 OK**（2026-12-13） |
| D341 | Mem 按址复制有条件行对 + 仅有备注无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondaddrpairbymulti-descnoptronly-batch.md](memcopycondaddrpairbymulti-descnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D342 | HW-W 按址复制有条件行对 + 导出冻且有指针址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondpairbymulti-exportfrozenptraddrs-batch.md](hwwritecopycondpairbymulti-exportfrozenptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D343 | Mem-R 按址复制有条件行对 + 导出未冻有指针址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopycondpairbymulti-exportunfrozenptraddrs-batch.md](memreadcopycondpairbymulti-exportunfrozenptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D344 | Mem-X 按址复制有条件行对 + 复制冻且无指针址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopycondpairbymulti-copyfrozennoptraddrs-batch.md](memexeccopycondpairbymulti-copyfrozennoptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D345 | HW-W 按址导出有条件行对 + 复制未冻无指针址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportcondpairbymulti-copyunfrozennoptraddrs-batch.md](hwwriteexportcondpairbymulti-copyunfrozennoptraddrs-batch.md) · **手测 OK**（2026-12-13） |
| D346 | Mem-R 按址导出有条件行对 + 冻全部有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportcondpairbymulti-freezefrozengroup-batch.md](memreadexportcondpairbymulti-freezefrozengroup-batch.md) · **手测 OK**（2026-12-13） |
| D347 | Mem-X 按址导出有条件行对 + 解冻全部有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportcondpairbymulti-unfreezefrozengroup-batch.md](memexecexportcondpairbymulti-unfreezefrozengroup-batch.md) · **手测 OK**（2026-12-13） |
| D348 | Soft 按址导出无条件行对 + 冻全部有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondpairbymulti-freezefrozendesc-batch.md](softexportuncondpairbymulti-freezefrozendesc-batch.md) · **手测 OK**（2026-12-13） |
| D349 | HW 按址导出无条件行对 + 解冻全部有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportuncondpairbymulti-unfreezefrozendesc-batch.md](hwexportuncondpairbymulti-unfreezefrozendesc-batch.md) · **手测 OK**（2026-12-13） |
| D350 | Mem 按址导出无条件行对 + 冻全部无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportuncondpairbymulti-freezeungroupall-batch.md](memexportuncondpairbymulti-freezeungroupall-batch.md) · **手测 OK**（2026-12-13） |
| D351 | Soft 按址复制无条件行对 + 解冻全部无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondpairbymulti-unfreezeungroupall-batch.md](softcopyuncondpairbymulti-unfreezeungroupall-batch.md) · **手测 OK**（2026-12-13） |
| D352 | HW 按址复制无条件行对 + 导出冻且有指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondpairbymulti-exportfrozenptrrows-batch.md](hwcopyuncondpairbymulti-exportfrozenptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D353 | Mem 按址复制无条件行对 + 导出未冻有指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondpairbymulti-exportunfrozenptrrows-batch.md](memcopyuncondpairbymulti-exportunfrozenptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D354 | HW-W 按址统计有条件址 + 复制冻且有指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritestatcondaddrbymulti-copyfrozenptrrows-batch.md](hwwritestatcondaddrbymulti-copyfrozenptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D355 | Mem-R 按址统计有条件址 + 复制未冻有指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadstatcondaddrbymulti-copyunfrozenptrrows-batch.md](memreadstatcondaddrbymulti-copyunfrozenptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D356 | Mem-X 按址统计有条件址 + 导出冻且无指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecstatcondaddrbymulti-exportfrozennoptrrows-batch.md](memexecstatcondaddrbymulti-exportfrozennoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D357 | Soft 按址统计有条件址 + 导出未冻无指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatcondaddrbymulti-exportunfrozennoptrrows-batch.md](softstatcondaddrbymulti-exportunfrozennoptrrows-batch.md) · **手测 OK**（2026-12-13） |
| D358 | HW 按址统计有条件址 + 全部统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwstatcondaddrbymulti-setalldescnoted-batch.md](hwstatcondaddrbymulti-setalldescnoted-batch.md) · **手测 OK**（2026-12-13） |
| D359 | Mem 按址统计有条件址 + 清空全部备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memstatcondaddrbymulti-clearalldesc-batch.md](memstatcondaddrbymulti-clearalldesc-batch.md) · **手测 OK**（2026-12-13） |
| D360 | HW-W 按址导出无条件址 + 全部统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportuncondaddrbymulti-setallgroupg2-batch.md](hwwriteexportuncondaddrbymulti-setallgroupg2-batch.md) · **手测 OK**（2026-12-13） |
| D361 | Mem-R 按址导出无条件址 + 清空全部分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportuncondaddrbymulti-clearallgroup-batch.md](memreadexportuncondaddrbymulti-clearallgroup-batch.md) · **手测 OK**（2026-12-13） |
| D362 | Mem-X 按址导出无条件址 + 反转全部冻结（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportuncondaddrbymulti-invertallfreeze-batch.md](memexecexportuncondaddrbymulti-invertallfreeze-batch.md) · **手测 OK**（2026-12-13） |
| D363 | Soft 按址复制无条件址 + 导出有组有备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondaddrbymulti2-exportgroupdescrows-batch.md](softcopyuncondaddrbymulti2-exportgroupdescrows-batch.md) · **手测 OK**（2026-12-13） |
| D364 | HW 按址复制无条件址 + 导出无组无备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondaddrbymulti2-exportungroupnodescrows-batch.md](hwcopyuncondaddrbymulti2-exportungroupnodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D365 | Mem 按址复制无条件址 + 复制有组无备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondaddrbymulti2-copygroupnodescrows-batch.md](memcopyuncondaddrbymulti2-copygroupnodescrows-batch.md) · **手测 OK**（2026-12-13） |
| D366 | HW-W 按址复制无条件址 + 复制无组有备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyuncondaddrbymulti-copyungroupdescrows-batch.md](hwwritecopyuncondaddrbymulti-copyungroupdescrows-batch.md) · **手测 OK**（2026-12-13） |
| D367 | Mem-R 按址复制无条件址 + 仅有备注有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyuncondaddrbymulti-descptronly-batch.md](memreadcopyuncondaddrbymulti-descptronly-batch.md) · **手测 OK**（2026-12-13） |
| D368 | Mem-X 按址复制无条件址 + 仅无备注无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyuncondaddrbymulti-nodescnoptronly-batch.md](memexeccopyuncondaddrbymulti-nodescnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D369 | Soft 按址导出有条件行对 + 仅无组有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondpairbymulti2-ungroupptronly-batch.md](softexportcondpairbymulti2-ungroupptronly-batch.md) · **手测 OK**（2026-12-13） |
| D370 | HW 按址导出有条件行对 + 仅有组无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondpairbymulti2-groupnoptronly-batch.md](hwexportcondpairbymulti2-groupnoptronly-batch.md) · **手测 OK**（2026-12-13） |
| D371 | Mem 按址导出有条件行对 + 仅冻且无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondpairbymulti2-frozenungrouponly-batch.md](memexportcondpairbymulti2-frozenungrouponly-batch.md) · **手测 OK**（2026-12-13） |
| D372 | Soft 按址统计有条件行对 + 导出冻且有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatcondpairbymulti-exportfrozendescaddrs-batch.md](softstatcondpairbymulti-exportfrozendescaddrs-batch.md) · 手测 OK |
| D373 | HW 按址统计有条件行对 + 导出未冻无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwstatcondpairbymulti-exportunfrozennodescaddrs-batch.md](hwstatcondpairbymulti-exportunfrozennodescaddrs-batch.md) · 手测 OK |
| D374 | Mem 按址统计有条件行对 + 复制冻且有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memstatcondpairbymulti-copyfrozendescaddrs-batch.md](memstatcondpairbymulti-copyfrozendescaddrs-batch.md) · 手测 OK |
| D375 | Soft 按址统计无条件行对 + 复制未冻无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatuncondpairbymulti-copyunfrozennodescaddrs-batch.md](softstatuncondpairbymulti-copyunfrozennodescaddrs-batch.md) · 手测 OK |
| D376 | HW 按址统计无条件行对 + 冻全部无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwstatuncondpairbymulti-freezeallnodesc-batch.md](hwstatuncondpairbymulti-freezeallnodesc-batch.md) · 手测 OK |
| D377 | Mem 按址统计无条件行对 + 解冻全部无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memstatuncondpairbymulti-unfreezeallnodesc-batch.md](memstatuncondpairbymulti-unfreezeallnodesc-batch.md) · 手测 OK |
| D378 | HW-W 按址复制无条件行对 + 导出冻且有组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyuncondpairbymulti-exportfrozengrouprows-batch.md](hwwritecopyuncondpairbymulti-exportfrozengrouprows-batch.md) · 手测 OK |
| D379 | Mem-R 按址复制无条件行对 + 导出未冻有组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyuncondpairbymulti-exportunfrozengrouprows-batch.md](memreadcopyuncondpairbymulti-exportunfrozengrouprows-batch.md) · 手测 OK |
| D380 | Mem-X 按址复制无条件行对 + 复制冻且无组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyuncondpairbymulti-copyfrozenungrouprows-batch.md](memexeccopyuncondpairbymulti-copyfrozenungrouprows-batch.md) · 手测 OK |
| D381 | HW-W 按址导出无条件行对 + 复制未冻无组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportuncondpairbymulti-copyunfrozenungrouprows-batch.md](hwwriteexportuncondpairbymulti-copyunfrozenungrouprows-batch.md) · 手测 OK |
| D382 | Mem-R 按址导出无条件行对 + 删除冻且有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportuncondpairbymulti-rmfrozenptr-batch.md](memreadexportuncondpairbymulti-rmfrozenptr-batch.md) · 手测 OK |
| D383 | Mem-X 按址导出无条件行对 + 删除未冻无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportuncondpairbymulti-rmunfrozennoptr-batch.md](memexecexportuncondpairbymulti-rmunfrozennoptr-batch.md) · 手测 OK |
| D384 | Soft 按址计数有条件行对 + 删除有组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondpairbymulti-rmgroupdesc-batch.md](softcountcondpairbymulti-rmgroupdesc-batch.md) · 手测 OK |
| D385 | HW 按址计数有条件行对 + 删除无组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountcondpairbymulti-rmungroupnodesc-batch.md](hwcountcondpairbymulti-rmungroupnodesc-batch.md) · 手测 OK |
| D386 | Mem 按址计数有条件行对 + 有组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountcondpairbymulti-setdescgrouped-batch.md](memcountcondpairbymulti-setdescgrouped-batch.md) · 手测 OK |
| D387 | HW-W 按址统计无条件址 + 无组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritestatuncondaddrbymulti-setdescungrouped-batch.md](hwwritestatuncondaddrbymulti-setdescungrouped-batch.md) · 手测 OK |
| D388 | Mem-R 按址统计无条件址 + 有备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadstatuncondaddrbymulti-setgroupdescribed-batch.md](memreadstatuncondaddrbymulti-setgroupdescribed-batch.md) · 手测 OK |
| D389 | Mem-X 按址统计无条件址 + 无备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecstatuncondaddrbymulti-setgroupundescribed-batch.md](memexecstatuncondaddrbymulti-setgroupundescribed-batch.md) · 手测 OK |
| D390 | Soft 按址复制有条件行对 + 导出冻且有指针址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondpairbymulti2-exportfrozenptraddrs2-batch.md](softcopycondpairbymulti2-exportfrozenptraddrs2-batch.md) · 手测 OK |
| D391 | HW 按址复制有条件行对 + 导出未冻无指针址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondpairbymulti2-exportunfrozennoptraddrs-batch.md](hwcopycondpairbymulti2-exportunfrozennoptraddrs-batch.md) · 手测 OK |
| D392 | Mem 按址复制有条件行对 + 复制冻且无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondpairbymulti2-copyfrozenungroupaddrs-batch.md](memcopycondpairbymulti2-copyfrozenungroupaddrs-batch.md) · 手测 OK |
| D393 | HW-W 按址统计有条件行对 + 复制未冻有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritestatcondpairbymulti-copyunfrozengroupaddrs-batch.md](hwwritestatcondpairbymulti-copyunfrozengroupaddrs-batch.md) · 手测 OK |
| D394 | Mem-R 按址统计有条件行对 + 仅冻且有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadstatcondpairbymulti-frozengrouponly-batch.md](memreadstatcondpairbymulti-frozengrouponly-batch.md) · 手测 OK |
| D395 | Mem-X 按址统计有条件行对 + 仅未冻有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecstatcondpairbymulti-unfrozengrouponly-batch.md](memexecstatcondpairbymulti-unfrozengrouponly-batch.md) · 手测 OK |
| D396 | Soft 按址统计无条件址 + 仅冻且有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softstatuncondaddrbymulti2-frozendesconly-batch.md](softstatuncondaddrbymulti2-frozendesconly-batch.md) · 手测 OK |
| D397 | HW 按址统计无条件址 + 仅未冻无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwstatuncondaddrbymulti2-unfrozennodesconly-batch.md](hwstatuncondaddrbymulti2-unfrozennodesconly-batch.md) · 手测 OK |
| D398 | Mem 按址统计无条件址 + 仅冻且有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memstatuncondaddrbymulti2-frozenptronly-batch.md](memstatuncondaddrbymulti2-frozenptronly-batch.md) · 手测 OK |
| D399 | HW-W 按址复制有条件行对 + 仅未冻有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondpairbymulti2-unfrozenptronly-batch.md](hwwritecopycondpairbymulti2-unfrozenptronly-batch.md) · 手测 OK |
| D400 | Mem-R 按址复制有条件行对 + 仅冻且无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopycondpairbymulti2-frozennoptronly-batch.md](memreadcopycondpairbymulti2-frozennoptronly-batch.md) · 手测 OK |
| D401 | Mem-X 按址复制有条件行对 + 仅未冻无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopycondpairbymulti2-unfrozennoptronly-batch.md](memexeccopycondpairbymulti2-unfrozennoptronly-batch.md) · 手测 OK |
| D402 | Soft 按址导出有条件行对Ⅲ + 删除冻且有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softexportcondpairbymulti3-rmfrozendesc-batch.md](softexportcondpairbymulti3-rmfrozendesc-batch.md) · 手测 OK |
| D403 | HW 按址导出有条件行对Ⅲ + 删除未冻无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwexportcondpairbymulti3-rmunfrozennodesc-batch.md](hwexportcondpairbymulti3-rmunfrozennodesc-batch.md) · 手测 OK |
| D404 | Mem 按址导出有条件行对Ⅲ + 删除冻且有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memexportcondpairbymulti3-rmfrozengroup-batch.md](memexportcondpairbymulti3-rmfrozengroup-batch.md) · 手测 OK |
| D405 | Soft 按址复制无条件行对Ⅱ + 删除未冻无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softcopyuncondpairbymulti2-rmunfrozenungroup-batch.md](softcopyuncondpairbymulti2-rmunfrozenungroup-batch.md) · 手测 OK |
| D406 | HW 按址复制无条件行对Ⅱ + 删除有指针有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwcopyuncondpairbymulti2-rmptrdesc-batch.md](hwcopyuncondpairbymulti2-rmptrdesc-batch.md) · 手测 OK |
| D407 | Mem 按址复制无条件行对Ⅱ + 删除无指针无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memcopyuncondpairbymulti2-rmnoptrnodesc-batch.md](memcopyuncondpairbymulti2-rmnoptrnodesc-batch.md) · 手测 OK |
| D408 | HW-W 按址统计无条件行对 + 冻行统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwwritecountuncondpairbymulti-setfrozendesc-batch.md](hwwritecountuncondpairbymulti-setfrozendesc-batch.md) · 手测 OK |
| D409 | Mem-R 按址统计无条件行对 + 未冻统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memreadcountuncondpairbymulti-setunfrozendesc-batch.md](memreadcountuncondpairbymulti-setunfrozendesc-batch.md) · 手测 OK |
| D410 | Mem-X 按址统计无条件行对 + 冻行统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memexeccountuncondpairbymulti-setfrozengroup-batch.md](memexeccountuncondpairbymulti-setfrozengroup-batch.md) · 手测 OK |
| D411 | Soft 按址导出无条件行对Ⅱ + 未冻统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softexportuncondpairbymulti2-setunfrozengroup-batch.md](softexportuncondpairbymulti2-setunfrozengroup-batch.md) · 手测 OK |
| D412 | HW 按址导出无条件行对Ⅱ + 清空冻行备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwexportuncondpairbymulti2-clearfrozendesc-batch.md](hwexportuncondpairbymulti2-clearfrozendesc-batch.md) · 手测 OK |
| D413 | Mem 按址导出无条件行对Ⅱ + 清空未冻分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memexportuncondpairbymulti2-clearunfrozengroup-batch.md](memexportuncondpairbymulti2-clearunfrozengroup-batch.md) · 手测 OK |
| D414 | HW-W 按址导出有条件行对Ⅱ + 删除有指针有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwwriteexportcondpairbymulti2-rmptrgroup-batch.md](hwwriteexportcondpairbymulti2-rmptrgroup-batch.md) · 手测 OK |
| D415 | Mem-R 按址导出有条件行对Ⅱ + 删除无指针无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memreadexportcondpairbymulti2-rmnoptrungroup-batch.md](memreadexportcondpairbymulti2-rmnoptrungroup-batch.md) · 手测 OK |
| D416 | Mem-X 按址导出有条件行对Ⅱ + 导出冻且有备注行Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memexecexportcondpairbymulti2-exportfrozendescrows2-batch.md](memexecexportcondpairbymulti2-exportfrozendescrows2-batch.md) · 手测 OK |
| D417 | Soft 按址统计无条件行对Ⅱ + 复制未冻无备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softcountuncondpairbymulti2-copyunfrozennodescrows-batch.md](softcountuncondpairbymulti2-copyunfrozennodescrows-batch.md) · 手测 OK |
| D418 | HW 按址统计无条件行对Ⅱ + 导出冻且有组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwcountuncondpairbymulti2-exportfrozengroupaddrs-batch.md](hwcountuncondpairbymulti2-exportfrozengroupaddrs-batch.md) · 手测 OK |
| D419 | Mem 按址统计无条件行对Ⅱ + 复制未冻无组址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memcountuncondpairbymulti2-copyunfrozenungroupaddrs-batch.md](memcountuncondpairbymulti2-copyunfrozenungroupaddrs-batch.md) · 手测 OK |
| D420 | HW-W 按址复制无条件址Ⅱ + 无指针统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwwritecopyuncondaddrbymulti2-setnoptrdesc-batch.md](hwwritecopyuncondaddrbymulti2-setnoptrdesc-batch.md) · 手测 OK |
| D421 | Mem-R 按址复制无条件址Ⅱ + 有指针统一分组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memreadcopyuncondaddrbymulti2-setptrgroup2-batch.md](memreadcopyuncondaddrbymulti2-setptrgroup2-batch.md) · 手测 OK |
| D422 | Mem-X 按址复制无条件址Ⅱ + 冻全部有组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memexeccopyuncondaddrbymulti2-freezegroupdesc-batch.md](memexeccopyuncondaddrbymulti2-freezegroupdesc-batch.md) · 手测 OK |
| D423 | Soft 按址导出无条件址Ⅱ + 解冻全部无组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softexportuncondaddrbymulti2-unfreezeungroupnodesc-batch.md](softexportuncondaddrbymulti2-unfreezeungroupnodesc-batch.md) · 手测 OK |
| D424 | HW 按址导出无条件址Ⅱ + 仅冻且有备注Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwexportuncondaddrbymulti2-filterfrozendesc2-batch.md](hwexportuncondaddrbymulti2-filterfrozendesc2-batch.md) · 手测 OK |
| D425 | Mem 按址导出无条件址Ⅱ + 仅未冻无备注Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memexportuncondaddrbymulti2-filterunfrozennodesc2-batch.md](memexportuncondaddrbymulti2-filterunfrozennodesc2-batch.md) · 手测 OK |
| D426 | Soft 按址复制有条件行对Ⅲ + 仅冻且有组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softcopycondpairbymulti3-filterfrozengroup2-batch.md](softcopycondpairbymulti3-filterfrozengroup2-batch.md) · 手测 OK |
| D427 | HW 按址复制有条件行对Ⅲ + 仅未冻无组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwcopycondpairbymulti3-filterunfrozenungroup2-batch.md](hwcopycondpairbymulti3-filterunfrozenungroup2-batch.md) · 手测 OK |
| D428 | Mem 按址复制有条件行对Ⅲ + 仅有备注有指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memcopycondpairbymulti3-filterdescptr2-batch.md](memcopycondpairbymulti3-filterdescptr2-batch.md) · 手测 OK |
| D429 | Soft 按址计数有条件行对Ⅲ + 仅无备注无指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [softcountcondpairbymulti3-filternodescnoptr2-batch.md](softcountcondpairbymulti3-filternodescnoptr2-batch.md) · 手测 OK |
| D430 | HW 按址计数有条件行对Ⅲ + 仅有组有指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [hwcountcondpairbymulti3-filtergroupptr2-batch.md](hwcountcondpairbymulti3-filtergroupptr2-batch.md) · 手测 OK |
| D431 | Mem 按址计数有条件行对Ⅲ + 仅无组无指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [memcountcondpairbymulti3-filterungroupnoptr2-batch.md](memcountcondpairbymulti3-filterungroupnoptr2-batch.md) · 手测 OK |
| D432 | Soft 按址复制无条件址Ⅱ + 冻且有组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondaddrbymulti2-setdescfrozengroup-batch.md](softcopyuncondaddrbymulti2-setdescfrozengroup-batch.md) · 手测 OK · 非宿主全集 |
| D433 | HW 按址复制无条件址Ⅱ + 未冻无组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondaddrbymulti2-setdescunfrozenungroup-batch.md](hwcopyuncondaddrbymulti2-setdescunfrozenungroup-batch.md) · 手测 OK · 非宿主全集 |
| D434 | Mem 按址复制无条件址Ⅱ + 冻且有备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondaddrbymulti2-setgroupfrozendesc-batch.md](memcopyuncondaddrbymulti2-setgroupfrozendesc-batch.md) · 手测 OK · 非宿主全集 |
| D435 | HW-W 按址复制无条件行对Ⅱ + 未冻无备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyuncondpairbymulti2-setgroupunfrozennodesc-batch.md](hwwritecopyuncondpairbymulti2-setgroupunfrozennodesc-batch.md) · 手测 OK · 非宿主全集 |
| D436 | Mem-R 按址复制无条件行对Ⅱ + 清空有指针备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyuncondpairbymulti2-cleardescptr-batch.md](memreadcopyuncondpairbymulti2-cleardescptr-batch.md) · 手测 OK · 非宿主全集 |
| D437 | Mem-X 按址复制无条件行对Ⅱ + 清空无指针备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyuncondpairbymulti2-cleardescnoptr-batch.md](memexeccopyuncondpairbymulti2-cleardescnoptr-batch.md) · 手测 OK · 非宿主全集 |
| D438 | Soft 按址统计无条件址Ⅱ + 清空有指针分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountuncondaddrbymulti2-cleargroupptr-batch.md](softcountuncondaddrbymulti2-cleargroupptr-batch.md) · 手测 OK · 非宿主全集 |
| D439 | HW 按址统计无条件址Ⅱ + 清空无指针分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountuncondaddrbymulti2-cleargroupnoptr-batch.md](hwcountuncondaddrbymulti2-cleargroupnoptr-batch.md) · 手测 OK · 非宿主全集 |
| D440 | Mem 按址统计无条件址Ⅱ + 有指针有组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountuncondaddrbymulti2-setdescptrgroup-batch.md](memcountuncondaddrbymulti2-setdescptrgroup-batch.md) · 手测 OK · 非宿主全集 |
| D441 | HW-W 按址导出无条件行对Ⅱ + 无指针无组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportuncondpairbymulti2-setdescnoptrungroup-batch.md](hwwriteexportuncondpairbymulti2-setdescnoptrungroup-batch.md) · 手测 OK · 非宿主全集 |
| D442 | Mem-R 按址导出无条件行对Ⅱ + 有指针有备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportuncondpairbymulti2-setgroupptrdesc-batch.md](memreadexportuncondpairbymulti2-setgroupptrdesc-batch.md) · 手测 OK · 非宿主全集 |
| D443 | Mem-X 按址导出无条件行对Ⅱ + 无指针无备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportuncondpairbymulti2-setgroupnoptrnodesc-batch.md](memexecexportuncondpairbymulti2-setgroupnoptrnodesc-batch.md) · 手测 OK · 非宿主全集 |
| D444 | Soft 按址导出有条件址Ⅱ + 导出冻且无组行Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondaddrbymulti2-exportfrozenungrouprows2-batch.md](softexportcondaddrbymulti2-exportfrozenungrouprows2-batch.md) · 手测 OK · 非宿主全集 |
| D445 | HW 按址导出有条件址Ⅱ + 复制未冻有备注行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondaddrbymulti2-copyunfrozendescrows-batch.md](hwexportcondaddrbymulti2-copyunfrozendescrows-batch.md) · 手测 OK · 非宿主全集 |
| D446 | Mem 按址导出有条件址Ⅱ + 导出冻且无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondaddrbymulti2-exportfrozennodescaddrs-batch.md](memexportcondaddrbymulti2-exportfrozennodescaddrs-batch.md) · 手测 OK · 非宿主全集 |
| D447 | Soft 按址统计有条件址Ⅲ + 复制未冻有组址Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondaddrbymulti3-copyunfrozengroupaddrs2-batch.md](softcountcondaddrbymulti3-copyunfrozengroupaddrs2-batch.md) · 手测 OK · 非宿主全集 |
| D448 | HW 按址统计有条件址Ⅲ + 冻全部有指针有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountcondaddrbymulti3-freezeptrdesc-batch.md](hwcountcondaddrbymulti3-freezeptrdesc-batch.md) · 手测 OK · 非宿主全集 |
| D449 | Mem 按址统计有条件址Ⅲ + 解冻全部无指针无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountcondaddrbymulti3-unfreezenoptrnodesc-batch.md](memcountcondaddrbymulti3-unfreezenoptrnodesc-batch.md) · 手测 OK · 非宿主全集 |
| D450 | Soft 按址复制有条件址Ⅱ + 删除冻且无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondaddrbymulti2-rmfrozennodesc-batch.md](softcopycondaddrbymulti2-rmfrozennodesc-batch.md) · 手测 OK · 非宿主全集 |
| D451 | HW 按址复制有条件址Ⅱ + 删除未冻有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondaddrbymulti2-rmunfrozendesc-batch.md](hwcopycondaddrbymulti2-rmunfrozendesc-batch.md) · 手测 OK · 非宿主全集 |
| D452 | Mem 按址复制有条件址Ⅱ + 删除冻且无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondaddrbymulti2-rmfrozenungroup-batch.md](memcopycondaddrbymulti2-rmfrozenungroup-batch.md) · 手测 OK · 非宿主全集 |
| D453 | Soft 按址导出无条件行对Ⅲ + 删除未冻有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondpairbymulti3-rmunfrozengroup-batch.md](softexportuncondpairbymulti3-rmunfrozengroup-batch.md) · 手测 OK · 非宿主全集 |
| D454 | HW 按址导出无条件行对Ⅲ + 导出冻且有指针行Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportuncondpairbymulti3-exportfrozenptrrows2-batch.md](hwexportuncondpairbymulti3-exportfrozenptrrows2-batch.md) · 手测 OK · 非宿主全集 |
| D455 | Mem 按址导出无条件行对Ⅲ + 复制未冻无指针行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportuncondpairbymulti3-copyunfrozennoptrrows-batch.md](memexportuncondpairbymulti3-copyunfrozennoptrrows-batch.md) · 手测 OK · 非宿主全集 |
| D456 | HW-W 按址导出无条件址Ⅱ + 仅冻且无备注Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportuncondaddrbymulti2-filterfrozennodesc2-batch.md](hwwriteexportuncondaddrbymulti2-filterfrozennodesc2-batch.md) · 手测 OK · 非宿主全集 |
| D457 | Mem-R 按址导出无条件址Ⅱ + 仅未冻有备注Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportuncondaddrbymulti2-filterunfrozendesc2-batch.md](memreadexportuncondaddrbymulti2-filterunfrozendesc2-batch.md) · 手测 OK · 非宿主全集 |
| D458 | Mem-X 按址导出无条件址Ⅱ + 仅冻且无组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportuncondaddrbymulti2-filterfrozenungroup2-batch.md](memexecexportuncondaddrbymulti2-filterfrozenungroup2-batch.md) · 手测 OK · 非宿主全集 |
| D459 | Soft 按址计数有条件行对Ⅳ + 仅未冻有组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondpairbymulti4-filterunfrozengroup2-batch.md](softcountcondpairbymulti4-filterunfrozengroup2-batch.md) · 手测 OK · 非宿主全集 |
| D460 | HW-W 按址统计有条件行对Ⅱ + 仅无备注有指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecountcondpairbymulti2-filternodescptr2-batch.md](hwwritecountcondpairbymulti2-filternodescptr2-batch.md) · 手测 OK · 非宿主全集 |
| D461 | Mem-X 按址统计有条件行对Ⅱ + 仅有备注无指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccountcondpairbymulti2-filterdescnoptr2-batch.md](memexeccountcondpairbymulti2-filterdescnoptr2-batch.md) · 手测 OK · 非宿主全集 |
| D462 | HW-W 按址统计无条件址Ⅱ + 冻且无组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecountuncondaddrbymulti2-setdescfrozenungroup-batch.md](hwwritecountuncondaddrbymulti2-setdescfrozenungroup-batch.md) |
| D463 | Mem-R 按址统计无条件址Ⅱ + 未冻有组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcountuncondaddrbymulti2-setdescunfrozengroup-batch.md](memreadcountuncondaddrbymulti2-setdescunfrozengroup-batch.md) |
| D464 | Mem-X 按址统计无条件址Ⅱ + 冻且无备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccountuncondaddrbymulti2-setgroupfrozennodesc-batch.md](memexeccountuncondaddrbymulti2-setgroupfrozennodesc-batch.md) |
| D465 | Soft 按址导出无条件址Ⅲ + 未冻有备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondaddrbymulti3-setgroupunfrozendesc-batch.md](softexportuncondaddrbymulti3-setgroupunfrozendesc-batch.md) |
| D466 | HW 按址导出无条件址Ⅲ + 有指针无组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportuncondaddrbymulti3-setdescptrungroup-batch.md](hwexportuncondaddrbymulti3-setdescptrungroup-batch.md) |
| D467 | Mem 按址导出无条件址Ⅲ + 无指针有组统一备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportuncondaddrbymulti3-setdescnoptrgroup-batch.md](memexportuncondaddrbymulti3-setdescnoptrgroup-batch.md) |
| D468 | HW-W 按址复制有条件址Ⅱ + 有指针无备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondaddrbymulti2-setgroupptrnodesc-batch.md](hwwritecopycondaddrbymulti2-setgroupptrnodesc-batch.md) |
| D469 | Mem-R 按址复制有条件址Ⅱ + 无指针有备注统一分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopycondaddrbymulti2-setgroupnoptrdesc-batch.md](memreadcopycondaddrbymulti2-setgroupnoptrdesc-batch.md) |
| D470 | Mem-X 按址复制有条件址Ⅱ + 清空冻且有组备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopycondaddrbymulti2-cleardescfrozengroup-batch.md](memexeccopycondaddrbymulti2-cleardescfrozengroup-batch.md) |
| D471 | Soft 按址复制无条件行对Ⅲ + 清空未冻无组备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondpairbymulti3-cleardescunfrozenungroup-batch.md](softcopyuncondpairbymulti3-cleardescunfrozenungroup-batch.md) |
| D472 | HW 按址复制无条件行对Ⅲ + 清空冻且有备注分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondpairbymulti3-cleargroupfrozendesc-batch.md](hwcopyuncondpairbymulti3-cleargroupfrozendesc-batch.md) |
| D473 | Mem 按址复制无条件行对Ⅲ + 清空未冻无备注分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondpairbymulti3-cleargroupunfrozennodesc-batch.md](memcopyuncondpairbymulti3-cleargroupunfrozennodesc-batch.md) |
| D474 | Soft 按址统计无条件行对Ⅲ + 清空有指针有组备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountuncondpairbymulti3-cleardescptrgroup-batch.md](softcountuncondpairbymulti3-cleardescptrgroup-batch.md) |
| D475 | HW 按址统计无条件行对Ⅲ + 清空无指针无组备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountuncondpairbymulti3-cleardescnoptrungroup-batch.md](hwcountuncondpairbymulti3-cleardescnoptrungroup-batch.md) |
| D476 | Mem 按址统计无条件行对Ⅲ + 清空有指针有备注分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountuncondpairbymulti3-cleargroupptrdesc-batch.md](memcountuncondpairbymulti3-cleargroupptrdesc-batch.md) |
| D477 | HW-W 按址统计有条件址Ⅱ + 清空无指针无备注分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecountcondaddrbymulti2-cleargroupnoptrnodesc-batch.md](hwwritecountcondaddrbymulti2-cleargroupnoptrnodesc-batch.md) |
| D478 | Mem-R 按址统计有条件址Ⅱ + 删除有指针无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcountcondaddrbymulti2-rmptrnodesc-batch.md](memreadcountcondaddrbymulti2-rmptrnodesc-batch.md) |
| D479 | Mem-X 按址统计有条件址Ⅱ + 删除无指针有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccountcondaddrbymulti2-rmnoptrdesc-batch.md](memexeccountcondaddrbymulti2-rmnoptrdesc-batch.md) |
| D480 | Soft 按址导出有条件行对Ⅳ + 删除有指针无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondpairbymulti4-rmptrungroup-batch.md](softexportcondpairbymulti4-rmptrungroup-batch.md) |
| D481 | HW 按址导出有条件行对Ⅳ + 删除无指针有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondpairbymulti4-rmnoptrgroup-batch.md](hwexportcondpairbymulti4-rmnoptrgroup-batch.md) |
| D482 | Mem 按址导出有条件行对Ⅳ + 导出冻且有组行Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondpairbymulti4-exportfrozengrouprows2-batch.md](memexportcondpairbymulti4-exportfrozengrouprows2-batch.md) |
| D483 | HW-W 按址导出有条件行对Ⅲ + 复制未冻无组行Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportcondpairbymulti3-copyunfrozenungrouprows2-batch.md](hwwriteexportcondpairbymulti3-copyunfrozenungrouprows2-batch.md) |
| D484 | Mem-R 按址导出有条件行对Ⅲ + 导出冻且有备注址Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportcondpairbymulti3-exportfrozendescaddrs2-batch.md](memreadexportcondpairbymulti3-exportfrozendescaddrs2-batch.md) |
| D485 | Mem-X 按址导出有条件行对Ⅲ + 复制未冻有指针行Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportcondpairbymulti3-copyunfrozenptrrows2-batch.md](memexecexportcondpairbymulti3-copyunfrozenptrrows2-batch.md) |
| D486 | Soft 按址复制有条件行对Ⅳ + 冻全部无组无备注Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondpairbymulti4-freezeungroupnodesc2-batch.md](softcopycondpairbymulti4-freezeungroupnodesc2-batch.md) |
| D487 | HW 按址复制有条件行对Ⅳ + 解冻全部有组有备注Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondpairbymulti4-unfreezegroupdesc2-batch.md](hwcopycondpairbymulti4-unfreezegroupdesc2-batch.md) |
| D488 | Mem 按址复制有条件行对Ⅳ + 仅冻且有指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondpairbymulti4-filterfrozenptr2-batch.md](memcopycondpairbymulti4-filterfrozenptr2-batch.md) |
| D489 | Mem-R 按址统计有条件行对Ⅱ + 仅未冻无指针Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcountcondpairbymulti2-filterunfrozennoptr2-batch.md](memreadcountcondpairbymulti2-filterunfrozennoptr2-batch.md) |
| D490 | Soft 按址统计有条件址Ⅳ + 仅有备注有组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondaddrbymulti4-filtergroupdesc2-batch.md](softcountcondaddrbymulti4-filtergroupdesc2-batch.md) |
| D491 | HW-W 按址复制有条件行对Ⅲ + 仅无备注无组Ⅱ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondpairbymulti3-filterungroupnodesc2-batch.md](hwwritecopycondpairbymulti3-filterungroupnodesc2-batch.md) |
| D492 | Soft 按址统计无条件址Ⅲ + 冻全部有组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountuncondaddrbymulti3-freezegroupnodesc-batch.md](softcountuncondaddrbymulti3-freezegroupnodesc-batch.md) |
| D493 | HW 按址统计无条件址Ⅲ + 解冻全部无组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountuncondaddrbymulti3-unfreezeungroupdesc-batch.md](hwcountuncondaddrbymulti3-unfreezeungroupdesc-batch.md) |
| D494 | Mem 按址统计无条件址Ⅲ + 冻全部有指针无组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountuncondaddrbymulti3-freezeptrungroup-batch.md](memcountuncondaddrbymulti3-freezeptrungroup-batch.md) |
| D495 | Soft 按址复制无条件址Ⅲ + 解冻全部无指针有组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopyuncondaddrbymulti3-unfreezenoptrgroup-batch.md](softcopyuncondaddrbymulti3-unfreezenoptrgroup-batch.md) |
| D496 | HW 按址复制无条件址Ⅲ + 冻全部有指针无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopyuncondaddrbymulti3-freezeptrnodesc-batch.md](hwcopyuncondaddrbymulti3-freezeptrnodesc-batch.md) |
| D497 | Mem 按址复制无条件址Ⅲ + 解冻全部无指针有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopyuncondaddrbymulti3-unfreezenoptrdesc-batch.md](memcopyuncondaddrbymulti3-unfreezenoptrdesc-batch.md) |
| D498 | HW-W 按址导出无条件址Ⅲ + 删除冻且有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportuncondaddrbymulti3-rmfrozenptr-batch.md](hwwriteexportuncondaddrbymulti3-rmfrozenptr-batch.md) |
| D499 | Mem-R 按址导出无条件址Ⅲ + 删除未冻无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportuncondaddrbymulti3-rmunfrozennoptr-batch.md](memreadexportuncondaddrbymulti3-rmunfrozennoptr-batch.md) |
| D500 | Mem-X 按址导出无条件址Ⅲ + 删除冻且无指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportuncondaddrbymulti3-rmfrozennoptr-batch.md](memexecexportuncondaddrbymulti3-rmfrozennoptr-batch.md) |
| D501 | HW-W 按址统计无条件行对Ⅲ + 删除未冻有指针（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecountuncondpairbymulti3-rmunfrozenptr-batch.md](hwwritecountuncondpairbymulti3-rmunfrozenptr-batch.md) |
| D502 | Mem-R 按址统计无条件行对Ⅲ + 有组统一备注 gdesc（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcountuncondpairbymulti3-setdescgroup-batch.md](memreadcountuncondpairbymulti3-setdescgroup-batch.md) |
| D503 | Mem-X 按址统计无条件行对Ⅲ + 无组统一备注 ugdesc（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccountuncondpairbymulti3-setdescungroup-batch.md](memexeccountuncondpairbymulti3-setdescungroup-batch.md) |
| D504 | Soft 按址导出无条件行对Ⅳ + 有备注统一分组 ddgrp（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondpairbymulti4-setgroupdesc-batch.md](softexportuncondpairbymulti4-setgroupdesc-batch.md) |
| D505 | HW 按址导出无条件行对Ⅳ + 无备注统一分组 ndgrp（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportuncondpairbymulti4-setgroupnodesc-batch.md](hwexportuncondpairbymulti4-setgroupnodesc-batch.md) |
| D506 | Mem 按址导出无条件行对Ⅳ + 冻行统一备注 fdesc2（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportuncondpairbymulti4-setdescfrozen2-batch.md](memexportuncondpairbymulti4-setdescfrozen2-batch.md) |
| D507 | HW-W 按址复制无条件址Ⅲ + 未冻统一备注 ufdesc2（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyuncondaddrbymulti3-setdescunfrozen2-batch.md](hwwritecopyuncondaddrbymulti3-setdescunfrozen2-batch.md) |
| D508 | Mem-R 按址复制无条件址Ⅲ + 冻行统一分组 fgrp2（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyuncondaddrbymulti3-setgroupfrozen2-batch.md](memreadcopyuncondaddrbymulti3-setgroupfrozen2-batch.md) |
| D509 | Mem-X 按址复制无条件址Ⅲ + 未冻统一分组 ufgrp2（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyuncondaddrbymulti3-setgroupunfrozen2-batch.md](memexeccopyuncondaddrbymulti3-setgroupunfrozen2-batch.md) |
| D510 | Soft 按址复制有条件址Ⅲ + 清空有组备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondaddrbymulti3-cleardescgroup-batch.md](softcopycondaddrbymulti3-cleardescgroup-batch.md) |
| D511 | HW 按址复制有条件址Ⅲ + 清空无组备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondaddrbymulti3-cleardescungroup-batch.md](hwcopycondaddrbymulti3-cleardescungroup-batch.md) |
| D512 | Mem 按址复制有条件址Ⅲ + 清空有备注分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondaddrbymulti3-cleargroupdesc-batch.md](memcopycondaddrbymulti3-cleargroupdesc-batch.md) |
| D513 | Soft 按址统计有条件行对Ⅴ + 清空无备注分组（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondpairbymulti5-cleargroupnodesc-batch.md](softcountcondpairbymulti5-cleargroupnodesc-batch.md) |
| D514 | HW 按址统计有条件行对Ⅴ + 删除有组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcountcondpairbymulti5-rmgroupdesc-batch.md](hwcountcondpairbymulti5-rmgroupdesc-batch.md) |
| D515 | Mem 按址统计有条件行对Ⅴ + 删除无组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcountcondpairbymulti5-rmungroupnodesc-batch.md](memcountcondpairbymulti5-rmungroupnodesc-batch.md) |
| D516 | Soft 按址导出有条件址Ⅲ + 删除有组无备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondaddrbymulti3-rmgroupnodesc-batch.md](softexportcondaddrbymulti3-rmgroupnodesc-batch.md) |
| D517 | HW 按址导出有条件址Ⅲ + 删除无组有备注（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondaddrbymulti3-rmungroupdesc-batch.md](hwexportcondaddrbymulti3-rmungroupdesc-batch.md) |
| D518 | Mem 按址导出有条件址Ⅲ + 导出冻且有组址Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondaddrbymulti3-exportfrozengroupaddrs3-batch.md](memexportcondaddrbymulti3-exportfrozengroupaddrs3-batch.md) |
| D519 | HW-W 按址复制无条件行对Ⅲ + 复制未冻无组址Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopyuncondpairbymulti3-copyunfrozenungroupaddrs3-batch.md](hwwritecopyuncondpairbymulti3-copyunfrozenungroupaddrs3-batch.md) |
| D520 | Mem-R 按址复制无条件行对Ⅲ + 导出冻且有备注行Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopyuncondpairbymulti3-exportfrozendescrows3-batch.md](memreadcopyuncondpairbymulti3-exportfrozendescrows3-batch.md) |
| D521 | Mem-X 按址复制无条件行对Ⅲ + 复制未冻无备注行Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopyuncondpairbymulti3-copyunfrozennodescrows3-batch.md](memexeccopyuncondpairbymulti3-copyunfrozennodescrows3-batch.md) |
| D522 | HW-W 按址导出无条件行对Ⅲ + 导出有指针有组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwriteexportuncondpairbymulti3-exportptrgrouprows-batch.md](hwwriteexportuncondpairbymulti3-exportptrgrouprows-batch.md) |
| D523 | Mem-R 按址导出无条件行对Ⅲ + 复制无指针无组行（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadexportuncondpairbymulti3-copynoptrungrouprows-batch.md](memreadexportuncondpairbymulti3-copynoptrungrouprows-batch.md) |
| D524 | Mem-X 按址导出无条件行对Ⅲ + 导出有指针有备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexecexportuncondpairbymulti3-exportptrdescaddrs-batch.md](memexecexportuncondpairbymulti3-exportptrdescaddrs-batch.md) |
| D525 | HW-W 按址统计有条件行对Ⅲ + 复制无指针无备注址（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecountcondpairbymulti3-copynoptrnodescaddrs-batch.md](hwwritecountcondpairbymulti3-copynoptrnodescaddrs-batch.md) |
| D526 | Mem-X 按址统计有条件行对Ⅲ + 仅冻Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccountcondpairbymulti3-filterfrozen3-batch.md](memexeccountcondpairbymulti3-filterfrozen3-batch.md) |
| D527 | Mem-R 按址统计有条件行对Ⅲ + 仅未冻Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcountcondpairbymulti3-filterunfrozen3-batch.md](memreadcountcondpairbymulti3-filterunfrozen3-batch.md) |
| D528 | Soft 按址导出有条件行对Ⅴ + 仅有组Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportcondpairbymulti5-filtergroup3-batch.md](softexportcondpairbymulti5-filtergroup3-batch.md) |
| D529 | HW 按址导出有条件行对Ⅴ + 仅无组Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwexportcondpairbymulti5-filterungroup3-batch.md](hwexportcondpairbymulti5-filterungroup3-batch.md) |
| D530 | Mem 按址导出有条件行对Ⅴ + 仅有备注Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexportcondpairbymulti5-filterdesc3-batch.md](memexportcondpairbymulti5-filterdesc3-batch.md) |
| D531 | Soft 按址复制有条件行对Ⅴ + 仅无备注Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcopycondpairbymulti5-filternodesc3-batch.md](softcopycondpairbymulti5-filternodesc3-batch.md) |
| D532 | HW 按址复制有条件行对Ⅴ + 仅有指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwcopycondpairbymulti5-filterptr3-batch.md](hwcopycondpairbymulti5-filterptr3-batch.md) |
| D533 | Mem 按址复制有条件行对Ⅴ + 仅无指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memcopycondpairbymulti5-filternoptr3-batch.md](memcopycondpairbymulti5-filternoptr3-batch.md) |
| D534 | HW-W 按址复制有条件行对Ⅳ + 仅冻且有组Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecopycondpairbymulti4-filterfrozengroup3-batch.md](hwwritecopycondpairbymulti4-filterfrozengroup3-batch.md) |
| D535 | Mem-R 按址复制有条件行对Ⅳ + 仅未冻无组Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcopycondpairbymulti4-filterunfrozenungroup3-batch.md](memreadcopycondpairbymulti4-filterunfrozenungroup3-batch.md) |
| D536 | Mem-X 按址复制有条件行对Ⅳ + 仅有备注有指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccopycondpairbymulti4-filterdescptr3-batch.md](memexeccopycondpairbymulti4-filterdescptr3-batch.md) |
| D537 | Soft 按址统计有条件址Ⅴ + 仅无备注无指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softcountcondaddrbymulti5-filternodescnoptr3-batch.md](softcountcondaddrbymulti5-filternodescnoptr3-batch.md) |
| D538 | HW-W 按址统计有条件址Ⅲ + 仅冻且无指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [hwwritecountcondaddrbymulti3-filterfrozennoptr3-batch.md](hwwritecountcondaddrbymulti3-filterfrozennoptr3-batch.md) |
| D539 | Mem-R 按址统计有条件址Ⅲ + 仅未冻有指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memreadcountcondaddrbymulti3-filterunfrozenptr3-batch.md](memreadcountcondaddrbymulti3-filterunfrozenptr3-batch.md) |
| D540 | Mem-X 按址统计有条件址Ⅲ + 仅有组有指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [memexeccountcondaddrbymulti3-filtergroupptr3-batch.md](memexeccountcondaddrbymulti3-filtergroupptr3-batch.md) |
| D541 | Soft 按址导出无条件址Ⅳ + 仅无组无指针Ⅲ（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | done | [softexportuncondaddrbymulti4-filterungroupnoptr3-batch.md](softexportuncondaddrbymulti4-filterungroupnoptr3-batch.md) |
| D542 | Soft 按址统计无条件址Ⅵ + 冻全部有组（★A+B）；子集 ≠ 全集 | done | [softcountuncondaddr542-b542-batch.md](softcountuncondaddr542-b542-batch.md) |
| D543 | HW 按址统计无条件址Ⅵ + 解冻全部有组（★A+B）；子集 ≠ 全集 | done | [hwcountuncondaddr543-b543-batch.md](hwcountuncondaddr543-b543-batch.md) |
| D544 | Mem 按址统计无条件址Ⅵ + 冻全部无组（★A+B）；子集 ≠ 全集 | done | [memcountuncondaddr544-b544-batch.md](memcountuncondaddr544-b544-batch.md) |
| D545 | Soft 按址复制无条件址Ⅵ + 解冻全部无组（★A+B）；子集 ≠ 全集 | done | [softcopyuncondaddr545-b545-batch.md](softcopyuncondaddr545-b545-batch.md) |
| D546 | HW 按址复制无条件址Ⅵ + 冻全部有备注（★A+B）；子集 ≠ 全集 | done | [hwcopyuncondaddr546-b546-batch.md](hwcopyuncondaddr546-b546-batch.md) |
| D547 | Mem 按址复制无条件址Ⅵ + 解冻全部有备注（★A+B）；子集 ≠ 全集 | done | [memcopyuncondaddr547-b547-batch.md](memcopyuncondaddr547-b547-batch.md) |
| D548 | Soft 按址导出无条件址Ⅵ + 冻全部无备注（★A+B）；子集 ≠ 全集 | done | [softexportuncondaddr548-b548-batch.md](softexportuncondaddr548-b548-batch.md) |
| D549 | HW 按址导出无条件址Ⅵ + 解冻全部无备注（★A+B）；子集 ≠ 全集 | done | [hwexportuncondaddr549-b549-batch.md](hwexportuncondaddr549-b549-batch.md) |
| D550 | Mem 按址导出无条件址Ⅵ + 冻全部有指针（★A+B）；子集 ≠ 全集 | done | [memexportuncondaddr550-b550-batch.md](memexportuncondaddr550-b550-batch.md) |
| D551 | Soft 按址统计无条件行对Ⅵ + 解冻全部有指针（★A+B）；子集 ≠ 全集 | done | [softcountuncondpair551-b551-batch.md](softcountuncondpair551-b551-batch.md) |
| D552 | HW 按址统计无条件行对Ⅵ + 冻全部无指针（★A+B）；子集 ≠ 全集 | done | [hwcountuncondpair552-b552-batch.md](hwcountuncondpair552-b552-batch.md) |
| D553 | Mem 按址统计无条件行对Ⅵ + 解冻全部无指针（★A+B）；子集 ≠ 全集 | done | [memcountuncondpair553-b553-batch.md](memcountuncondpair553-b553-batch.md) |
| D554 | Soft 按址复制无条件行对Ⅵ + 清空全部备注（★A+B）；子集 ≠ 全集 | done | [softcopyuncondpair554-b554-batch.md](softcopyuncondpair554-b554-batch.md) |
| D555 | HW 按址复制无条件行对Ⅵ + 清空全部分组（★A+B）；子集 ≠ 全集 | done | [hwcopyuncondpair555-b555-batch.md](hwcopyuncondpair555-b555-batch.md) |
| D556 | Mem 按址复制无条件行对Ⅵ + 删除全部冻结（★A+B）；子集 ≠ 全集 | done | [memcopyuncondpair556-b556-batch.md](memcopyuncondpair556-b556-batch.md) |
| D557 | Soft 按址导出无条件行对Ⅵ + 删除全部未冻（★A+B）；子集 ≠ 全集 | done | [softexportuncondpair557-b557-batch.md](softexportuncondpair557-b557-batch.md) |
| D558 | HW 按址导出无条件行对Ⅵ + 删除全部无备注（★A+B）；子集 ≠ 全集 | done | [hwexportuncondpair558-b558-batch.md](hwexportuncondpair558-b558-batch.md) |
| D559 | Mem 按址导出无条件行对Ⅵ + 删除全部无组（★A+B）；子集 ≠ 全集 | done | [memexportuncondpair559-b559-batch.md](memexportuncondpair559-b559-batch.md) |
| D560 | Soft 按址统计有条件址Ⅵ + 删除全部指针（★A+B）；子集 ≠ 全集 | done | [softcountcondaddr560-b560-batch.md](softcountcondaddr560-b560-batch.md) |
| D561 | HW 按址统计有条件址Ⅵ + 删除全部非指针（★A+B）；子集 ≠ 全集 | done | [hwcountcondaddr561-b561-batch.md](hwcountcondaddr561-b561-batch.md) |
| D562 | Mem 按址统计有条件址Ⅵ + 全表统一备注 allnote（★A+B）；子集 ≠ 全集 | done | [memcountcondaddr562-b562-batch.md](memcountcondaddr562-b562-batch.md) |
| D563 | Soft 按址复制有条件址Ⅵ + 全表统一分组 allgrp（★A+B）；子集 ≠ 全集 | done | [softcopycondaddr563-b563-batch.md](softcopycondaddr563-b563-batch.md) |
| D564 | HW 按址复制有条件址Ⅵ + 清空全部指针基（★A+B）；子集 ≠ 全集 | done | [hwcopycondaddr564-b564-batch.md](hwcopycondaddr564-b564-batch.md) |
| D565 | Mem 按址复制有条件址Ⅵ + 全部标指针基（★A+B）；子集 ≠ 全集 | done | [memcopycondaddr565-b565-batch.md](memcopycondaddr565-b565-batch.md) |
| D566 | Soft 按址导出有条件址Ⅵ + 全部清指针基（★A+B）；子集 ≠ 全集 | done | [softexportcondaddr566-b566-batch.md](softexportcondaddr566-b566-batch.md) |
| D567 | HW 按址导出有条件址Ⅵ + 冻有组有备注（★A+B）；子集 ≠ 全集 | done | [hwexportcondaddr567-b567-batch.md](hwexportcondaddr567-b567-batch.md) |
| D568 | Mem 按址导出有条件址Ⅵ + 解冻有组有备注（★A+B）；子集 ≠ 全集 | done | [memexportcondaddr568-b568-batch.md](memexportcondaddr568-b568-batch.md) |
| D569 | Soft 按址统计有条件行对Ⅵ + 冻无组无备注（★A+B）；子集 ≠ 全集 | done | [softcountcondpair569-b569-batch.md](softcountcondpair569-b569-batch.md) |
| D570 | HW 按址统计有条件行对Ⅵ + 解冻无组无备注（★A+B）；子集 ≠ 全集 | done | [hwcountcondpair570-b570-batch.md](hwcountcondpair570-b570-batch.md) |
| D571 | Mem 按址统计有条件行对Ⅵ + 冻有指针有备注（★A+B）；子集 ≠ 全集 | done | [memcountcondpair571-b571-batch.md](memcountcondpair571-b571-batch.md) |
| D572 | Soft 按址复制有条件行对Ⅵ + 解冻有指针有备注（★A+B）；子集 ≠ 全集 | done | [softcopycondpair572-b572-batch.md](softcopycondpair572-b572-batch.md) |
| D573 | HW 按址复制有条件行对Ⅵ + 冻无指针无备注（★A+B）；子集 ≠ 全集 | done | [hwcopycondpair573-b573-batch.md](hwcopycondpair573-b573-batch.md) |
| D574 | Mem 按址复制有条件行对Ⅵ + 解冻无指针无备注（★A+B）；子集 ≠ 全集 | done | [memcopycondpair574-b574-batch.md](memcopycondpair574-b574-batch.md) |
| D575 | Soft 按址导出有条件行对Ⅵ + 冻有指针有组（★A+B）；子集 ≠ 全集 | done | [softexportcondpair575-b575-batch.md](softexportcondpair575-b575-batch.md) |
| D576 | HW 按址导出有条件行对Ⅵ + 解冻有指针有组（★A+B）；子集 ≠ 全集 | done | [hwexportcondpair576-b576-batch.md](hwexportcondpair576-b576-batch.md) |
| D577 | Mem 按址导出有条件行对Ⅵ + 冻无指针无组（★A+B）；子集 ≠ 全集 | done | [memexportcondpair577-b577-batch.md](memexportcondpair577-b577-batch.md) |
| D578 | HW-W 按址统计无条件址Ⅵ + 解冻无指针无组（★A+B）；子集 ≠ 全集 | done | [hwwritecountuncondaddr578-b578-batch.md](hwwritecountuncondaddr578-b578-batch.md) |
| D579 | Mem-R 按址统计无条件址Ⅵ + 有指针统一备注 pnote（★A+B）；子集 ≠ 全集 | done | [memreadcountuncondaddr579-b579-batch.md](memreadcountuncondaddr579-b579-batch.md) |
| D580 | Mem-X 按址统计无条件址Ⅵ + 无指针统一备注 npnote（★A+B）；子集 ≠ 全集 | done | [memexeccountuncondaddr580-b580-batch.md](memexeccountuncondaddr580-b580-batch.md) |
| D581 | HW-W 按址复制无条件址Ⅵ + 有指针统一分组 pgrp（★A+B）；子集 ≠ 全集 | done | [hwwritecopyuncondaddr581-b581-batch.md](hwwritecopyuncondaddr581-b581-batch.md) |
| D582 | Mem-R 按址复制无条件址Ⅵ + 无指针统一分组 npgrp（★A+B）；子集 ≠ 全集 | done | [memreadcopyuncondaddr582-b582-batch.md](memreadcopyuncondaddr582-b582-batch.md) |
| D583 | Mem-X 按址复制无条件址Ⅵ + 清空有指针备注（★A+B）；子集 ≠ 全集 | done | [memexeccopyuncondaddr583-b583-batch.md](memexeccopyuncondaddr583-b583-batch.md) |
| D584 | HW-W 按址导出无条件址Ⅵ + 清空无指针备注（★A+B）；子集 ≠ 全集 | done | [hwwriteexportuncondaddr584-b584-batch.md](hwwriteexportuncondaddr584-b584-batch.md) |
| D585 | Mem-R 按址导出无条件址Ⅵ + 清空有指针分组（★A+B）；子集 ≠ 全集 | done | [memreadexportuncondaddr585-b585-batch.md](memreadexportuncondaddr585-b585-batch.md) |
| D586 | Mem-X 按址导出无条件址Ⅵ + 清空无指针分组（★A+B）；子集 ≠ 全集 | done | [memexecexportuncondaddr586-b586-batch.md](memexecexportuncondaddr586-b586-batch.md) |
| D587 | HW-W 按址统计无条件行对Ⅵ + 删除冻且有指针（★A+B）；子集 ≠ 全集 | done | [hwwritecountuncondpair587-b587-batch.md](hwwritecountuncondpair587-b587-batch.md) |
| D588 | Mem-R 按址统计无条件行对Ⅵ + 删除未冻无指针（★A+B）；子集 ≠ 全集 | done | [memreadcountuncondpair588-b588-batch.md](memreadcountuncondpair588-b588-batch.md) |
| D589 | Mem-X 按址统计无条件行对Ⅵ + 导出冻行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexeccountuncondpair589-b589-batch.md](memexeccountuncondpair589-b589-batch.md) |
| D590 | HW-W 按址复制无条件行对Ⅵ + 复制未冻行Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwritecopyuncondpair590-b590-batch.md](hwwritecopyuncondpair590-b590-batch.md) |
| D591 | Mem-R 按址复制无条件行对Ⅵ + 导出有组行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadcopyuncondpair591-b591-batch.md](memreadcopyuncondpair591-b591-batch.md) |
| D592 | Mem-X 按址复制无条件行对Ⅵ + 复制无组行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexeccopyuncondpair592-b592-batch.md](memexeccopyuncondpair592-b592-batch.md) |
| D593 | HW-W 按址导出无条件行对Ⅵ + 导出有备注行Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwriteexportuncondpair593-b593-batch.md](hwwriteexportuncondpair593-b593-batch.md) |
| D594 | Mem-R 按址导出无条件行对Ⅵ + 复制无备注行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadexportuncondpair594-b594-batch.md](memreadexportuncondpair594-b594-batch.md) |
| D595 | Mem-X 按址导出无条件行对Ⅵ + 导出有指针行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexecexportuncondpair595-b595-batch.md](memexecexportuncondpair595-b595-batch.md) |
| D596 | HW-W 按址统计有条件址Ⅵ + 复制无指针行Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwritecountcondaddr596-b596-batch.md](hwwritecountcondaddr596-b596-batch.md) |
| D597 | Mem-R 按址统计有条件址Ⅵ + 导出冻且有组行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadcountcondaddr597-b597-batch.md](memreadcountcondaddr597-b597-batch.md) |
| D598 | Mem-X 按址统计有条件址Ⅵ + 复制未冻无组行Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexeccountcondaddr598-b598-batch.md](memexeccountcondaddr598-b598-batch.md) |
| D599 | HW-W 按址复制有条件址Ⅵ + 导出冻且有备注址Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwritecopycondaddr599-b599-batch.md](hwwritecopycondaddr599-b599-batch.md) |
| D600 | Mem-R 按址复制有条件址Ⅵ + 复制未冻无备注址Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadcopycondaddr600-b600-batch.md](memreadcopycondaddr600-b600-batch.md) |
| D601 | Mem-X 按址复制有条件址Ⅵ + 导出有指针有组址Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexeccopycondaddr601-b601-batch.md](memexeccopycondaddr601-b601-batch.md) |
| D602 | HW-W 按址统计有条件行对Ⅵ + 复制无指针无组址Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwritecountcondpair602-b602-batch.md](hwwritecountcondpair602-b602-batch.md) |
| D603 | Mem-R 按址统计有条件行对Ⅵ + 仅冻Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadcountcondpair603-b603-batch.md](memreadcountcondpair603-b603-batch.md) |
| D604 | Mem-X 按址统计有条件行对Ⅵ + 仅未冻Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexeccountcondpair604-b604-batch.md](memexeccountcondpair604-b604-batch.md) |
| D605 | HW-W 按址复制有条件行对Ⅵ + 仅有组Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwritecopycondpair605-b605-batch.md](hwwritecopycondpair605-b605-batch.md) |
| D606 | Mem-R 按址复制有条件行对Ⅵ + 仅无组Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadcopycondpair606-b606-batch.md](memreadcopycondpair606-b606-batch.md) |
| D607 | Mem-X 按址复制有条件行对Ⅵ + 仅有备注Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexeccopycondpair607-b607-batch.md](memexeccopycondpair607-b607-batch.md) |
| D608 | HW-W 按址导出有条件行对Ⅵ + 仅无备注Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwwriteexportcondpair608-b608-batch.md](hwwriteexportcondpair608-b608-batch.md) |
| D609 | Mem-R 按址导出有条件行对Ⅵ + 仅有指针Ⅳ（★A+B）；子集 ≠ 全集 | done | [memreadexportcondpair609-b609-batch.md](memreadexportcondpair609-b609-batch.md) |
| D610 | Mem-X 按址导出有条件行对Ⅵ + 仅无指针Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexecexportcondpair610-b610-batch.md](memexecexportcondpair610-b610-batch.md) |
| D611 | Soft 按址统计行Ⅵ + 仅冻且有组Ⅳ（★A+B）；子集 ≠ 全集 | done | [softcountrow611-b611-batch.md](softcountrow611-b611-batch.md) |
| D612 | HW 按址统计行Ⅵ + 仅冻且有备注Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwcountrow612-b612-batch.md](hwcountrow612-b612-batch.md) |
| D613 | Mem 按址统计行Ⅵ + 仅冻且无备注Ⅳ（★A+B）；子集 ≠ 全集 | done | [memcountrow613-b613-batch.md](memcountrow613-b613-batch.md) |
| D614 | Soft 按址复制行Ⅵ + 仅冻且无组Ⅳ（★A+B）；子集 ≠ 全集 | done | [softcopyrow614-b614-batch.md](softcopyrow614-b614-batch.md) |
| D615 | HW 按址复制行Ⅵ + 仅未冻无组Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwcopyrow615-b615-batch.md](hwcopyrow615-b615-batch.md) |
| D616 | Mem 按址复制行Ⅵ + 仅未冻有组Ⅳ（★A+B）；子集 ≠ 全集 | done | [memcopyrow616-b616-batch.md](memcopyrow616-b616-batch.md) |
| D617 | Soft 按址导出行Ⅵ + 仅未冻有备注Ⅳ（★A+B）；子集 ≠ 全集 | done | [softexportrow617-b617-batch.md](softexportrow617-b617-batch.md) |
| D618 | HW 按址导出行Ⅵ + 仅未冻无备注Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwexportrow618-b618-batch.md](hwexportrow618-b618-batch.md) |
| D619 | Mem 按址导出行Ⅵ + 仅有备注有组Ⅳ（★A+B）；子集 ≠ 全集 | done | [memexportrow619-b619-batch.md](memexportrow619-b619-batch.md) |
| D620 | Soft 按址复制址Ⅵ + 仅无备注有组Ⅳ（★A+B）；子集 ≠ 全集 | done | [softcopyaddr620-b620-batch.md](softcopyaddr620-b620-batch.md) |
| D621 | HW 按址复制址Ⅵ + 仅有备注无组Ⅳ（★A+B）；子集 ≠ 全集 | done | [hwcopyaddr621-b621-batch.md](hwcopyaddr621-b621-batch.md) |
| D622 | Soft 按址复制行Ⅶ + 冻全部有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d622-copysoftbreakpointsbymulti-b-batch.md](d622-copysoftbreakpointsbymulti-b-batch.md) |
| D623 | HW 按址复制行Ⅶ + 解冻全部有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d623-copyhwbreakpointsbymulti-b-batch.md](d623-copyhwbreakpointsbymulti-b-batch.md) |
| D624 | Mem 按址复制行Ⅶ + 冻全部无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d624-copymembreakpointsbymulti-b-batch.md](d624-copymembreakpointsbymulti-b-batch.md) |
| D625 | Soft 按址导出行Ⅶ + 解冻全部无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d625-exportsoftbreakpointsbymulti-b-batch.md](d625-exportsoftbreakpointsbymulti-b-batch.md) |
| D626 | HW 按址导出行Ⅶ + 冻全部有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d626-exporthwbreakpointsbymulti-b-batch.md](d626-exporthwbreakpointsbymulti-b-batch.md) |
| D627 | Mem 按址导出行Ⅶ + 解冻全部有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d627-exportmembreakpointsbymulti-b-batch.md](d627-exportmembreakpointsbymulti-b-batch.md) |
| D628 | Soft 按址统计行Ⅶ + 冻全部无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d628-countsoftbreakpointsbymulti-b-batch.md](d628-countsoftbreakpointsbymulti-b-batch.md) |
| D629 | HW-W 按址复制行Ⅶ + 解冻全部无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d629-copyhwwritebreakpointsbymult-b-batch.md](d629-copyhwwritebreakpointsbymult-b-batch.md) |
| D630 | Mem-R 按址复制行Ⅶ + 冻全部有指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d630-copymemreadbreakpointsbymult-b-batch.md](d630-copymemreadbreakpointsbymult-b-batch.md) |
| D631 | Mem-X 按址复制行Ⅶ + 解冻全部有指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d631-copymemexecutebreakpointsbym-b-batch.md](d631-copymemexecutebreakpointsbym-b-batch.md) |
| D632 | Soft 按址复制址Ⅶ + 冻全部无指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d632-copysoftbreakpointaddressesb-b-batch.md](d632-copysoftbreakpointaddressesb-b-batch.md) |
| D633 | HW 按址复制址Ⅶ + 解冻全部无指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d633-copyhwbreakpointaddressesbym-b-batch.md](d633-copyhwbreakpointaddressesbym-b-batch.md) |
| D634 | Mem 按址复制址Ⅶ + 清空全部备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d634-copymembreakpointaddressesby-b-batch.md](d634-copymembreakpointaddressesby-b-batch.md) |
| D635 | Soft 按址导出址Ⅶ + 清空全部分组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d635-exportsoftbreakpointaddresse-b-batch.md](d635-exportsoftbreakpointaddresse-b-batch.md) |
| D636 | HW 按址导出址Ⅶ + 删除全部冻结Ⅴ（★A+B）；子集 ≠ 全集 | open | [d636-exporthwbreakpointaddressesb-b-batch.md](d636-exporthwbreakpointaddressesb-b-batch.md) |
| D637 | Mem 按址导出址Ⅶ + 删除全部未冻Ⅴ（★A+B）；子集 ≠ 全集 | open | [d637-exportmembreakpointaddresses-b-batch.md](d637-exportmembreakpointaddresses-b-batch.md) |
| D638 | HW-W 按址导出行Ⅶ + 删除全部无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d638-exporthwwritebreakpointsbymu-b-batch.md](d638-exporthwwritebreakpointsbymu-b-batch.md) |
| D639 | Mem-R 按址导出行Ⅶ + 删除全部无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d639-exportmemreadbreakpointsbymu-b-batch.md](d639-exportmemreadbreakpointsbymu-b-batch.md) |
| D640 | Mem-X 按址导出行Ⅶ + 删除全部指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d640-exportmemexecutebreakpointsb-b-batch.md](d640-exportmemexecutebreakpointsb-b-batch.md) |
| D641 | HW-W 按址统计行Ⅶ + 删除全部非指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d641-counthwwritebreakpointsbymul-b-batch.md](d641-counthwwritebreakpointsbymul-b-batch.md) |
| D642 | Mem-R 按址统计行Ⅶ + 全表备注 note5（★A+B）；子集 ≠ 全集 | open | [d642-countmemreadbreakpointsbymul-b-batch.md](d642-countmemreadbreakpointsbymul-b-batch.md) |
| D643 | Mem-X 按址统计行Ⅶ + 全表分组 grp5（★A+B）；子集 ≠ 全集 | open | [d643-countmemexecutebreakpointsby-b-batch.md](d643-countmemexecutebreakpointsby-b-batch.md) |
| D644 | HW-W 按址复制址Ⅶ + 清空指针基Ⅴ（★A+B）；子集 ≠ 全集 | open | [d644-copyhwwritebreakpointaddress-b-batch.md](d644-copyhwwritebreakpointaddress-b-batch.md) |
| D645 | Mem-R 按址复制址Ⅶ + 全部标指针基Ⅴ（★A+B）；子集 ≠ 全集 | open | [d645-copymemreadbreakpointaddress-b-batch.md](d645-copymemreadbreakpointaddress-b-batch.md) |
| D646 | Mem-X 按址复制址Ⅶ + 全部清指针基Ⅴ（★A+B）；子集 ≠ 全集 | open | [d646-copymemexecutebreakpointaddr-b-batch.md](d646-copymemexecutebreakpointaddr-b-batch.md) |
| D647 | Soft 按址复制有条件行Ⅶ + 冻有组无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d647-copysoftconditionalbreakpoin-b-batch.md](d647-copysoftconditionalbreakpoin-b-batch.md) |
| D648 | HW 按址复制有条件行Ⅶ + 解冻有组无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d648-copyhwconditionalbreakpoints-b-batch.md](d648-copyhwconditionalbreakpoints-b-batch.md) |
| D649 | Mem 按址复制有条件行Ⅶ + 冻无组有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d649-copymemconditionalbreakpoint-b-batch.md](d649-copymemconditionalbreakpoint-b-batch.md) |
| D650 | Soft 按址导出有条件行Ⅶ + 解冻无组有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d650-exportsoftconditionalbreakpo-b-batch.md](d650-exportsoftconditionalbreakpo-b-batch.md) |
| D651 | HW 按址导出有条件行Ⅶ + 冻有指针无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d651-exporthwconditionalbreakpoin-b-batch.md](d651-exporthwconditionalbreakpoin-b-batch.md) |
| D652 | Mem 按址导出有条件行Ⅶ + 解冻有指针无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d652-exportmemconditionalbreakpoi-b-batch.md](d652-exportmemconditionalbreakpoi-b-batch.md) |
| D653 | HW-W 按址复制有条件行Ⅶ + 冻无指针有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d653-copyhwwriteconditionalbreakp-b-batch.md](d653-copyhwwriteconditionalbreakp-b-batch.md) |
| D654 | Mem-R 按址复制有条件行Ⅶ + 解冻无指针有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d654-copymemreadconditionalbreakp-b-batch.md](d654-copymemreadconditionalbreakp-b-batch.md) |
| D655 | Mem-X 按址复制有条件行Ⅶ + 冻有指针无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d655-copymemexecuteconditionalbre-b-batch.md](d655-copymemexecuteconditionalbre-b-batch.md) |
| D656 | Soft 按址复制无条件行Ⅶ + 解冻有指针无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d656-copysoftunconditionalbreakpo-b-batch.md](d656-copysoftunconditionalbreakpo-b-batch.md) |
| D657 | HW 按址复制无条件行Ⅶ + 冻无指针有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d657-copyhwunconditionalbreakpoin-b-batch.md](d657-copyhwunconditionalbreakpoin-b-batch.md) |
| D658 | Mem 按址复制无条件行Ⅶ + 解冻无指针有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d658-copymemunconditionalbreakpoi-b-batch.md](d658-copymemunconditionalbreakpoi-b-batch.md) |
| D659 | Soft 按址导出无条件行Ⅶ + 冻行备注 f5（★A+B）；子集 ≠ 全集 | open | [d659-exportsoftunconditionalbreak-b-batch.md](d659-exportsoftunconditionalbreak-b-batch.md) |
| D660 | HW 按址导出无条件行Ⅶ + 未冻备注 uf5（★A+B）；子集 ≠ 全集 | open | [d660-exporthwunconditionalbreakpo-b-batch.md](d660-exporthwunconditionalbreakpo-b-batch.md) |
| D661 | Mem 按址导出无条件行Ⅶ + 冻行分组 fg5（★A+B）；子集 ≠ 全集 | open | [d661-exportmemunconditionalbreakp-b-batch.md](d661-exportmemunconditionalbreakp-b-batch.md) |
| D662 | Soft 按址统计有条件行Ⅶ + 未冻分组 ufg5（★A+B）；子集 ≠ 全集 | open | [d662-countsoftconditionalbreakpoi-b-batch.md](d662-countsoftconditionalbreakpoi-b-batch.md) |
| D663 | HW 按址统计有条件行Ⅶ + 有组备注 g5（★A+B）；子集 ≠ 全集 | open | [d663-counthwconditionalbreakpoint-b-batch.md](d663-counthwconditionalbreakpoint-b-batch.md) |
| D664 | Mem 按址统计有条件行Ⅶ + 无组备注 ug5（★A+B）；子集 ≠ 全集 | open | [d664-countmemconditionalbreakpoin-b-batch.md](d664-countmemconditionalbreakpoin-b-batch.md) |
| D665 | Soft 按址统计无条件行Ⅶ + 有备注分组 d5（★A+B）；子集 ≠ 全集 | open | [d665-countsoftunconditionalbreakp-b-batch.md](d665-countsoftunconditionalbreakp-b-batch.md) |
| D666 | HW-W 按址导出有条件行Ⅶ + 无备注分组 nd5（★A+B）；子集 ≠ 全集 | open | [d666-exporthwwriteconditionalbrea-b-batch.md](d666-exporthwwriteconditionalbrea-b-batch.md) |
| D667 | Mem-R 按址导出有条件行Ⅶ + 删冻有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d667-exportmemreadconditionalbrea-b-batch.md](d667-exportmemreadconditionalbrea-b-batch.md) |
| D668 | Mem-X 按址导出有条件行Ⅶ + 删未冻无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d668-exportmemexecuteconditionalb-b-batch.md](d668-exportmemexecuteconditionalb-b-batch.md) |
| D669 | HW-W 按址复制无条件行Ⅶ + 删冻有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d669-copyhwwriteunconditionalbrea-b-batch.md](d669-copyhwwriteunconditionalbrea-b-batch.md) |
| D670 | Mem-R 按址复制无条件行Ⅶ + 删未冻无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d670-copymemreadunconditionalbrea-b-batch.md](d670-copymemreadunconditionalbrea-b-batch.md) |
| D671 | Mem-X 按址复制无条件行Ⅶ + 导出冻行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d671-copymemexecuteunconditionalb-b-batch.md](d671-copymemexecuteunconditionalb-b-batch.md) |
| D672 | Soft 按址复制有条件址Ⅶ + 复制未冻行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d672-copysoftconditionalbreakpoin-b-batch.md](d672-copysoftconditionalbreakpoin-b-batch.md) |
| D673 | HW 按址复制有条件址Ⅶ + 导出有组行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d673-copyhwconditionalbreakpointa-b-batch.md](d673-copyhwconditionalbreakpointa-b-batch.md) |
| D674 | Mem 按址复制有条件址Ⅶ + 复制无组行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d674-copymemconditionalbreakpoint-b-batch.md](d674-copymemconditionalbreakpoint-b-batch.md) |
| D675 | Soft 按址导出有条件址Ⅶ + 导出有备注行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d675-exportsoftconditionalbreakpo-b-batch.md](d675-exportsoftconditionalbreakpo-b-batch.md) |
| D676 | HW 按址导出有条件址Ⅶ + 复制无备注行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d676-exporthwconditionalbreakpoin-b-batch.md](d676-exporthwconditionalbreakpoin-b-batch.md) |
| D677 | Mem 按址导出有条件址Ⅶ + 导出有指针行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d677-exportmemconditionalbreakpoi-b-batch.md](d677-exportmemconditionalbreakpoi-b-batch.md) |
| D678 | Soft 按址复制无条件址Ⅶ + 复制无指针行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d678-copysoftunconditionalbreakpo-b-batch.md](d678-copysoftunconditionalbreakpo-b-batch.md) |
| D679 | HW 按址复制无条件址Ⅶ + 导出冻有组行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d679-copyhwunconditionalbreakpoin-b-batch.md](d679-copyhwunconditionalbreakpoin-b-batch.md) |
| D680 | Mem 按址复制无条件址Ⅶ + 复制未冻无组行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d680-copymemunconditionalbreakpoi-b-batch.md](d680-copymemunconditionalbreakpoi-b-batch.md) |
| D681 | Soft 按址导出无条件址Ⅶ + 导出冻有备注址Ⅴ（★A+B）；子集 ≠ 全集 | open | [d681-exportsoftunconditionalbreak-b-batch.md](d681-exportsoftunconditionalbreak-b-batch.md) |
| D682 | HW 按址导出无条件址Ⅶ + 复制未冻无备注址Ⅴ（★A+B）；子集 ≠ 全集 | open | [d682-exporthwunconditionalbreakpo-b-batch.md](d682-exporthwunconditionalbreakpo-b-batch.md) |
| D683 | Mem 按址导出无条件址Ⅶ + 导出指针有组址Ⅴ（★A+B）；子集 ≠ 全集 | open | [d683-exportmemunconditionalbreakp-b-batch.md](d683-exportmemunconditionalbreakp-b-batch.md) |
| D684 | Soft 按址统计无条件址Ⅶ + 复制无指针无组址Ⅴ（★A+B）；子集 ≠ 全集 | open | [d684-countsoftunconditionalbreakp-b-batch.md](d684-countsoftunconditionalbreakp-b-batch.md) |
| D685 | HW 按址统计无条件址Ⅶ + 导出冻有指针行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d685-counthwunconditionalbreakpoi-b-batch.md](d685-counthwunconditionalbreakpoi-b-batch.md) |
| D686 | Mem 按址统计无条件址Ⅶ + 复制未冻无指针行Ⅴ（★A+B）；子集 ≠ 全集 | open | [d686-countmemunconditionalbreakpo-b-batch.md](d686-countmemunconditionalbreakpo-b-batch.md) |
| D687 | HW-W 按址统计有条件行Ⅶ + 仅冻Ⅴ（★A+B）；子集 ≠ 全集 | open | [d687-counthwwriteconditionalbreak-b-batch.md](d687-counthwwriteconditionalbreak-b-batch.md) |
| D688 | Mem-R 按址统计有条件行Ⅶ + 仅未冻Ⅴ（★A+B）；子集 ≠ 全集 | open | [d688-countmemreadconditionalbreak-b-batch.md](d688-countmemreadconditionalbreak-b-batch.md) |
| D689 | Mem-X 按址统计有条件行Ⅶ + 仅有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d689-countmemexecuteconditionalbr-b-batch.md](d689-countmemexecuteconditionalbr-b-batch.md) |
| D690 | HW-W 按址统计无条件行Ⅶ + 仅无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d690-counthwwriteunconditionalbre-b-batch.md](d690-counthwwriteunconditionalbre-b-batch.md) |
| D691 | Mem-R 按址统计无条件行Ⅶ + 仅有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d691-countmemreadunconditionalbre-b-batch.md](d691-countmemreadunconditionalbre-b-batch.md) |
| D692 | Mem-X 按址统计无条件行Ⅶ + 仅无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d692-countmemexecuteunconditional-b-batch.md](d692-countmemexecuteunconditional-b-batch.md) |
| D693 | Soft 按址统计有条件址Ⅶ + 仅有指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d693-countsoftconditionalbreakpoi-b-batch.md](d693-countsoftconditionalbreakpoi-b-batch.md) |
| D694 | HW 按址统计有条件址Ⅶ + 仅无指针Ⅴ（★A+B）；子集 ≠ 全集 | open | [d694-counthwconditionalbreakpoint-b-batch.md](d694-counthwconditionalbreakpoint-b-batch.md) |
| D695 | Mem 按址统计有条件址Ⅶ + 仅冻且有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d695-countmemconditionalbreakpoin-b-batch.md](d695-countmemconditionalbreakpoin-b-batch.md) |
| D696 | HW-W 按址复制有条件址Ⅶ + 仅冻且有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d696-copyhwwriteconditionalbreakp-b-batch.md](d696-copyhwwriteconditionalbreakp-b-batch.md) |
| D697 | Mem-R 按址复制有条件址Ⅶ + 仅冻且无备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d697-copymemreadconditionalbreakp-b-batch.md](d697-copymemreadconditionalbreakp-b-batch.md) |
| D698 | Mem-X 按址复制有条件址Ⅶ + 仅冻且无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d698-copymemexecuteconditionalbre-b-batch.md](d698-copymemexecuteconditionalbre-b-batch.md) |
| D699 | Soft 按址导出有条件行对Ⅶ + 仅未冻无组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d699-exportsoftconditionalbreakpo-b-batch.md](d699-exportsoftconditionalbreakpo-b-batch.md) |
| D700 | HW 按址导出有条件行对Ⅶ + 仅未冻有组Ⅴ（★A+B）；子集 ≠ 全集 | open | [d700-exporthwconditionalbreakpoin-b-batch.md](d700-exporthwconditionalbreakpoin-b-batch.md) |
| D701 | Mem 按址导出有条件行对Ⅶ + 仅未冻有备注Ⅴ（★A+B）；子集 ≠ 全集 | open | [d701-exportmemconditionalbreakpoi-b-batch.md](d701-exportmemconditionalbreakpoi-b-batch.md) |
| D402 Soft 按址导出有条件行对Ⅲ+删除冻且有备注：[softexportcondpairbymulti3-rmfrozendesc-batch.md](softexportcondpairbymulti3-rmfrozendesc-batch.md)（**编通待手测** · 子集）  
D403 HW 按址导出有条件行对Ⅲ+删除未冻无备注：[hwexportcondpairbymulti3-rmunfrozennodesc-batch.md](hwexportcondpairbymulti3-rmunfrozennodesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D404 Mem 按址导出有条件行对Ⅲ+删除冻且有组：[memexportcondpairbymulti3-rmfrozengroup-batch.md](memexportcondpairbymulti3-rmfrozengroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D405 Soft 按址复制无条件行对Ⅱ+删除未冻无组：[softcopyuncondpairbymulti2-rmunfrozenungroup-batch.md](softcopyuncondpairbymulti2-rmunfrozenungroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D406 HW 按址复制无条件行对Ⅱ+删除有指针有备注：[hwcopyuncondpairbymulti2-rmptrdesc-batch.md](hwcopyuncondpairbymulti2-rmptrdesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D407 Mem 按址复制无条件行对Ⅱ+删除无指针无备注：[memcopyuncondpairbymulti2-rmnoptrnodesc-batch.md](memcopyuncondpairbymulti2-rmnoptrnodesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D408 HW-W 按址统计无条件行对+冻行统一备注：[hwwritecountuncondpairbymulti-setfrozendesc-batch.md](hwwritecountuncondpairbymulti-setfrozendesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D409 Mem-R 按址统计无条件行对+未冻统一备注：[memreadcountuncondpairbymulti-setunfrozendesc-batch.md](memreadcountuncondpairbymulti-setunfrozendesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D410 Mem-X 按址统计无条件行对+冻行统一分组：[memexeccountuncondpairbymulti-setfrozengroup-batch.md](memexeccountuncondpairbymulti-setfrozengroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D411 Soft 按址导出无条件行对Ⅱ+未冻统一分组：[softexportuncondpairbymulti2-setunfrozengroup-batch.md](softexportuncondpairbymulti2-setunfrozengroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D412 HW 按址导出无条件行对Ⅱ+清空冻行备注：[hwexportuncondpairbymulti2-clearfrozendesc-batch.md](hwexportuncondpairbymulti2-clearfrozendesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D413 Mem 按址导出无条件行对Ⅱ+清空未冻分组：[memexportuncondpairbymulti2-clearunfrozengroup-batch.md](memexportuncondpairbymulti2-clearunfrozengroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D414 HW-W 按址导出有条件行对Ⅱ+删除有指针有组：[hwwriteexportcondpairbymulti2-rmptrgroup-batch.md](hwwriteexportcondpairbymulti2-rmptrgroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D415 Mem-R 按址导出有条件行对Ⅱ+删除无指针无组：[memreadexportcondpairbymulti2-rmnoptrungroup-batch.md](memreadexportcondpairbymulti2-rmnoptrungroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D416 Mem-X 按址导出有条件行对Ⅱ+导出冻且有备注行Ⅱ：[memexecexportcondpairbymulti2-exportfrozendescrows2-batch.md](memexecexportcondpairbymulti2-exportfrozendescrows2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D417 Soft 按址统计无条件行对Ⅱ+复制未冻无备注行：[softcountuncondpairbymulti2-copyunfrozennodescrows-batch.md](softcountuncondpairbymulti2-copyunfrozennodescrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D418 HW 按址统计无条件行对Ⅱ+导出冻且有组址：[hwcountuncondpairbymulti2-exportfrozengroupaddrs-batch.md](hwcountuncondpairbymulti2-exportfrozengroupaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D419 Mem 按址统计无条件行对Ⅱ+复制未冻无组址：[memcountuncondpairbymulti2-copyunfrozenungroupaddrs-batch.md](memcountuncondpairbymulti2-copyunfrozenungroupaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D420 HW-W 按址复制无条件址Ⅱ+无指针统一备注：[hwwritecopyuncondaddrbymulti2-setnoptrdesc-batch.md](hwwritecopyuncondaddrbymulti2-setnoptrdesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D421 Mem-R 按址复制无条件址Ⅱ+有指针统一分组Ⅱ：[memreadcopyuncondaddrbymulti2-setptrgroup2-batch.md](memreadcopyuncondaddrbymulti2-setptrgroup2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D422 Mem-X 按址复制无条件址Ⅱ+冻全部有组有备注：[memexeccopyuncondaddrbymulti2-freezegroupdesc-batch.md](memexeccopyuncondaddrbymulti2-freezegroupdesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D423 Soft 按址导出无条件址Ⅱ+解冻全部无组无备注：[softexportuncondaddrbymulti2-unfreezeungroupnodesc-batch.md](softexportuncondaddrbymulti2-unfreezeungroupnodesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D424 HW 按址导出无条件址Ⅱ+仅冻且有备注Ⅱ：[hwexportuncondaddrbymulti2-filterfrozendesc2-batch.md](hwexportuncondaddrbymulti2-filterfrozendesc2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D425 Mem 按址导出无条件址Ⅱ+仅未冻无备注Ⅱ：[memexportuncondaddrbymulti2-filterunfrozennodesc2-batch.md](memexportuncondaddrbymulti2-filterunfrozennodesc2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D426 Soft 按址复制有条件行对Ⅲ+仅冻且有组Ⅱ：[softcopycondpairbymulti3-filterfrozengroup2-batch.md](softcopycondpairbymulti3-filterfrozengroup2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D427 HW 按址复制有条件行对Ⅲ+仅未冻无组Ⅱ：[hwcopycondpairbymulti3-filterunfrozenungroup2-batch.md](hwcopycondpairbymulti3-filterunfrozenungroup2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D428 Mem 按址复制有条件行对Ⅲ+仅有备注有指针Ⅱ：[memcopycondpairbymulti3-filterdescptr2-batch.md](memcopycondpairbymulti3-filterdescptr2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D429 Soft 按址计数有条件行对Ⅲ+仅无备注无指针Ⅱ：[softcountcondpairbymulti3-filternodescnoptr2-batch.md](softcountcondpairbymulti3-filternodescnoptr2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D430 HW 按址计数有条件行对Ⅲ+仅有组有指针Ⅱ：[hwcountcondpairbymulti3-filtergroupptr2-batch.md](hwcountcondpairbymulti3-filtergroupptr2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D431 Mem 按址计数有条件行对Ⅲ+仅无组无指针Ⅱ：[memcountcondpairbymulti3-filterungroupnoptr2-batch.md](memcountcondpairbymulti3-filterungroupnoptr2-batch.md)（**手测 OK · 非宿主全集** · 子集）  

D432 Soft 按址复制无条件址Ⅱ+冻且有组统一备注：[softcopyuncondaddrbymulti2-setdescfrozengroup-batch.md](softcopyuncondaddrbymulti2-setdescfrozengroup-batch.md)（**手测 OK** · 子集）  
D433 HW 按址复制无条件址Ⅱ+未冻无组统一备注：[hwcopyuncondaddrbymulti2-setdescunfrozenungroup-batch.md](hwcopyuncondaddrbymulti2-setdescunfrozenungroup-batch.md)（**手测 OK** · 子集）  
D434 Mem 按址复制无条件址Ⅱ+冻且有备注统一分组：[memcopyuncondaddrbymulti2-setgroupfrozendesc-batch.md](memcopyuncondaddrbymulti2-setgroupfrozendesc-batch.md)（**手测 OK** · 子集）  
D435 HW-W 按址复制无条件行对Ⅱ+未冻无备注统一分组：[hwwritecopyuncondpairbymulti2-setgroupunfrozennodesc-batch.md](hwwritecopyuncondpairbymulti2-setgroupunfrozennodesc-batch.md)（**手测 OK** · 子集）  
D436 Mem-R 按址复制无条件行对Ⅱ+清空有指针备注：[memreadcopyuncondpairbymulti2-cleardescptr-batch.md](memreadcopyuncondpairbymulti2-cleardescptr-batch.md)（**手测 OK** · 子集）  
D437 Mem-X 按址复制无条件行对Ⅱ+清空无指针备注：[memexeccopyuncondpairbymulti2-cleardescnoptr-batch.md](memexeccopyuncondpairbymulti2-cleardescnoptr-batch.md)（**手测 OK** · 子集）  
D438 Soft 按址统计无条件址Ⅱ+清空有指针分组：[softcountuncondaddrbymulti2-cleargroupptr-batch.md](softcountuncondaddrbymulti2-cleargroupptr-batch.md)（**手测 OK** · 子集）  
D439 HW 按址统计无条件址Ⅱ+清空无指针分组：[hwcountuncondaddrbymulti2-cleargroupnoptr-batch.md](hwcountuncondaddrbymulti2-cleargroupnoptr-batch.md)（**手测 OK** · 子集）  
D440 Mem 按址统计无条件址Ⅱ+有指针有组统一备注：[memcountuncondaddrbymulti2-setdescptrgroup-batch.md](memcountuncondaddrbymulti2-setdescptrgroup-batch.md)（**手测 OK** · 子集）  
D441 HW-W 按址导出无条件行对Ⅱ+无指针无组统一备注：[hwwriteexportuncondpairbymulti2-setdescnoptrungroup-batch.md](hwwriteexportuncondpairbymulti2-setdescnoptrungroup-batch.md)（**手测 OK** · 子集）  
D442 Mem-R 按址导出无条件行对Ⅱ+有指针有备注统一分组：[memreadexportuncondpairbymulti2-setgroupptrdesc-batch.md](memreadexportuncondpairbymulti2-setgroupptrdesc-batch.md)（**手测 OK** · 子集）  
D443 Mem-X 按址导出无条件行对Ⅱ+无指针无备注统一分组：[memexecexportuncondpairbymulti2-setgroupnoptrnodesc-batch.md](memexecexportuncondpairbymulti2-setgroupnoptrnodesc-batch.md)（**手测 OK** · 子集）  
D444 Soft 按址导出有条件址Ⅱ+导出冻且无组行Ⅱ：[softexportcondaddrbymulti2-exportfrozenungrouprows2-batch.md](softexportcondaddrbymulti2-exportfrozenungrouprows2-batch.md)（**手测 OK** · 子集）  
D445 HW 按址导出有条件址Ⅱ+复制未冻有备注行：[hwexportcondaddrbymulti2-copyunfrozendescrows-batch.md](hwexportcondaddrbymulti2-copyunfrozendescrows-batch.md)（**手测 OK** · 子集）  
D446 Mem 按址导出有条件址Ⅱ+导出冻且无备注址：[memexportcondaddrbymulti2-exportfrozennodescaddrs-batch.md](memexportcondaddrbymulti2-exportfrozennodescaddrs-batch.md)（**手测 OK** · 子集）  
D447 Soft 按址统计有条件址Ⅲ+复制未冻有组址Ⅱ：[softcountcondaddrbymulti3-copyunfrozengroupaddrs2-batch.md](softcountcondaddrbymulti3-copyunfrozengroupaddrs2-batch.md)（**手测 OK** · 子集）  
D448 HW 按址统计有条件址Ⅲ+冻全部有指针有备注：[hwcountcondaddrbymulti3-freezeptrdesc-batch.md](hwcountcondaddrbymulti3-freezeptrdesc-batch.md)（**手测 OK** · 子集）  
D449 Mem 按址统计有条件址Ⅲ+解冻全部无指针无备注：[memcountcondaddrbymulti3-unfreezenoptrnodesc-batch.md](memcountcondaddrbymulti3-unfreezenoptrnodesc-batch.md)（**手测 OK** · 子集）  
D450 Soft 按址复制有条件址Ⅱ+删除冻且无备注：[softcopycondaddrbymulti2-rmfrozennodesc-batch.md](softcopycondaddrbymulti2-rmfrozennodesc-batch.md)（**手测 OK** · 子集）  
D451 HW 按址复制有条件址Ⅱ+删除未冻有备注：[hwcopycondaddrbymulti2-rmunfrozendesc-batch.md](hwcopycondaddrbymulti2-rmunfrozendesc-batch.md)（**手测 OK** · 子集）  
D452 Mem 按址复制有条件址Ⅱ+删除冻且无组：[memcopycondaddrbymulti2-rmfrozenungroup-batch.md](memcopycondaddrbymulti2-rmfrozenungroup-batch.md)（**手测 OK** · 子集）  
D453 Soft 按址导出无条件行对Ⅲ+删除未冻有组：[softexportuncondpairbymulti3-rmunfrozengroup-batch.md](softexportuncondpairbymulti3-rmunfrozengroup-batch.md)（**手测 OK** · 子集）  
D454 HW 按址导出无条件行对Ⅲ+导出冻且有指针行Ⅱ：[hwexportuncondpairbymulti3-exportfrozenptrrows2-batch.md](hwexportuncondpairbymulti3-exportfrozenptrrows2-batch.md)（**手测 OK** · 子集）  
D455 Mem 按址导出无条件行对Ⅲ+复制未冻无指针行：[memexportuncondpairbymulti3-copyunfrozennoptrrows-batch.md](memexportuncondpairbymulti3-copyunfrozennoptrrows-batch.md)（**手测 OK** · 子集）  
D456 HW-W 按址导出无条件址Ⅱ+仅冻且无备注Ⅱ：[hwwriteexportuncondaddrbymulti2-filterfrozennodesc2-batch.md](hwwriteexportuncondaddrbymulti2-filterfrozennodesc2-batch.md)（**手测 OK** · 子集）  
D457 Mem-R 按址导出无条件址Ⅱ+仅未冻有备注Ⅱ：[memreadexportuncondaddrbymulti2-filterunfrozendesc2-batch.md](memreadexportuncondaddrbymulti2-filterunfrozendesc2-batch.md)（**手测 OK** · 子集）  
D458 Mem-X 按址导出无条件址Ⅱ+仅冻且无组Ⅱ：[memexecexportuncondaddrbymulti2-filterfrozenungroup2-batch.md](memexecexportuncondaddrbymulti2-filterfrozenungroup2-batch.md)（**手测 OK** · 子集）  
D459 Soft 按址计数有条件行对Ⅳ+仅未冻有组Ⅱ：[softcountcondpairbymulti4-filterunfrozengroup2-batch.md](softcountcondpairbymulti4-filterunfrozengroup2-batch.md)（**手测 OK** · 子集）  
D460 HW-W 按址统计有条件行对Ⅱ+仅无备注有指针Ⅱ：[hwwritecountcondpairbymulti2-filternodescptr2-batch.md](hwwritecountcondpairbymulti2-filternodescptr2-batch.md)（**手测 OK** · 子集）  
D461 Mem-X 按址统计有条件行对Ⅱ+仅有备注无指针Ⅱ：[memexeccountcondpairbymulti2-filterdescnoptr2-batch.md](memexeccountcondpairbymulti2-filterdescnoptr2-batch.md)（**手测 OK** · 子集）  
D462 HW-W 按址统计无条件址Ⅱ + 冻且无组统一备注：[hwwritecountuncondaddrbymulti2-setdescfrozenungroup-batch.md](hwwritecountuncondaddrbymulti2-setdescfrozenungroup-batch.md)（**手测 OK** · 子集）
D463 Mem-R 按址统计无条件址Ⅱ + 未冻有组统一备注：[memreadcountuncondaddrbymulti2-setdescunfrozengroup-batch.md](memreadcountuncondaddrbymulti2-setdescunfrozengroup-batch.md)（**手测 OK** · 子集）
D464 Mem-X 按址统计无条件址Ⅱ + 冻且无备注统一分组：[memexeccountuncondaddrbymulti2-setgroupfrozennodesc-batch.md](memexeccountuncondaddrbymulti2-setgroupfrozennodesc-batch.md)（**手测 OK** · 子集）
D465 Soft 按址导出无条件址Ⅲ + 未冻有备注统一分组：[softexportuncondaddrbymulti3-setgroupunfrozendesc-batch.md](softexportuncondaddrbymulti3-setgroupunfrozendesc-batch.md)（**手测 OK** · 子集）
D466 HW 按址导出无条件址Ⅲ + 有指针无组统一备注：[hwexportuncondaddrbymulti3-setdescptrungroup-batch.md](hwexportuncondaddrbymulti3-setdescptrungroup-batch.md)（**手测 OK** · 子集）
D467 Mem 按址导出无条件址Ⅲ + 无指针有组统一备注：[memexportuncondaddrbymulti3-setdescnoptrgroup-batch.md](memexportuncondaddrbymulti3-setdescnoptrgroup-batch.md)（**手测 OK** · 子集）
D468 HW-W 按址复制有条件址Ⅱ + 有指针无备注统一分组：[hwwritecopycondaddrbymulti2-setgroupptrnodesc-batch.md](hwwritecopycondaddrbymulti2-setgroupptrnodesc-batch.md)（**手测 OK** · 子集）
D469 Mem-R 按址复制有条件址Ⅱ + 无指针有备注统一分组：[memreadcopycondaddrbymulti2-setgroupnoptrdesc-batch.md](memreadcopycondaddrbymulti2-setgroupnoptrdesc-batch.md)（**手测 OK** · 子集）
D470 Mem-X 按址复制有条件址Ⅱ + 清空冻且有组备注：[memexeccopycondaddrbymulti2-cleardescfrozengroup-batch.md](memexeccopycondaddrbymulti2-cleardescfrozengroup-batch.md)（**手测 OK** · 子集）
D471 Soft 按址复制无条件行对Ⅲ + 清空未冻无组备注：[softcopyuncondpairbymulti3-cleardescunfrozenungroup-batch.md](softcopyuncondpairbymulti3-cleardescunfrozenungroup-batch.md)（**手测 OK** · 子集）
D472 HW 按址复制无条件行对Ⅲ + 清空冻且有备注分组：[hwcopyuncondpairbymulti3-cleargroupfrozendesc-batch.md](hwcopyuncondpairbymulti3-cleargroupfrozendesc-batch.md)（**手测 OK** · 子集）
D473 Mem 按址复制无条件行对Ⅲ + 清空未冻无备注分组：[memcopyuncondpairbymulti3-cleargroupunfrozennodesc-batch.md](memcopyuncondpairbymulti3-cleargroupunfrozennodesc-batch.md)（**手测 OK** · 子集）
D474 Soft 按址统计无条件行对Ⅲ + 清空有指针有组备注：[softcountuncondpairbymulti3-cleardescptrgroup-batch.md](softcountuncondpairbymulti3-cleardescptrgroup-batch.md)（**手测 OK** · 子集）
D475 HW 按址统计无条件行对Ⅲ + 清空无指针无组备注：[hwcountuncondpairbymulti3-cleardescnoptrungroup-batch.md](hwcountuncondpairbymulti3-cleardescnoptrungroup-batch.md)（**手测 OK** · 子集）
D476 Mem 按址统计无条件行对Ⅲ + 清空有指针有备注分组：[memcountuncondpairbymulti3-cleargroupptrdesc-batch.md](memcountuncondpairbymulti3-cleargroupptrdesc-batch.md)（**手测 OK** · 子集）
D477 HW-W 按址统计有条件址Ⅱ + 清空无指针无备注分组：[hwwritecountcondaddrbymulti2-cleargroupnoptrnodesc-batch.md](hwwritecountcondaddrbymulti2-cleargroupnoptrnodesc-batch.md)（**手测 OK** · 子集）
D478 Mem-R 按址统计有条件址Ⅱ + 删除有指针无备注：[memreadcountcondaddrbymulti2-rmptrnodesc-batch.md](memreadcountcondaddrbymulti2-rmptrnodesc-batch.md)（**手测 OK** · 子集）
D479 Mem-X 按址统计有条件址Ⅱ + 删除无指针有备注：[memexeccountcondaddrbymulti2-rmnoptrdesc-batch.md](memexeccountcondaddrbymulti2-rmnoptrdesc-batch.md)（**手测 OK** · 子集）
D480 Soft 按址导出有条件行对Ⅳ + 删除有指针无组：[softexportcondpairbymulti4-rmptrungroup-batch.md](softexportcondpairbymulti4-rmptrungroup-batch.md)（**手测 OK** · 子集）
D481 HW 按址导出有条件行对Ⅳ + 删除无指针有组：[hwexportcondpairbymulti4-rmnoptrgroup-batch.md](hwexportcondpairbymulti4-rmnoptrgroup-batch.md)（**手测 OK** · 子集）
D482 Mem 按址导出有条件行对Ⅳ + 导出冻且有组行Ⅱ：[memexportcondpairbymulti4-exportfrozengrouprows2-batch.md](memexportcondpairbymulti4-exportfrozengrouprows2-batch.md)（**手测 OK** · 子集）
D483 HW-W 按址导出有条件行对Ⅲ + 复制未冻无组行Ⅱ：[hwwriteexportcondpairbymulti3-copyunfrozenungrouprows2-batch.md](hwwriteexportcondpairbymulti3-copyunfrozenungrouprows2-batch.md)（**手测 OK** · 子集）
D484 Mem-R 按址导出有条件行对Ⅲ + 导出冻且有备注址Ⅱ：[memreadexportcondpairbymulti3-exportfrozendescaddrs2-batch.md](memreadexportcondpairbymulti3-exportfrozendescaddrs2-batch.md)（**手测 OK** · 子集）
D485 Mem-X 按址导出有条件行对Ⅲ + 复制未冻有指针行Ⅱ：[memexecexportcondpairbymulti3-copyunfrozenptrrows2-batch.md](memexecexportcondpairbymulti3-copyunfrozenptrrows2-batch.md)（**手测 OK** · 子集）
D486 Soft 按址复制有条件行对Ⅳ + 冻全部无组无备注Ⅱ：[softcopycondpairbymulti4-freezeungroupnodesc2-batch.md](softcopycondpairbymulti4-freezeungroupnodesc2-batch.md)（**手测 OK** · 子集）
D487 HW 按址复制有条件行对Ⅳ + 解冻全部有组有备注Ⅱ：[hwcopycondpairbymulti4-unfreezegroupdesc2-batch.md](hwcopycondpairbymulti4-unfreezegroupdesc2-batch.md)（**手测 OK** · 子集）
D488 Mem 按址复制有条件行对Ⅳ + 仅冻且有指针Ⅱ：[memcopycondpairbymulti4-filterfrozenptr2-batch.md](memcopycondpairbymulti4-filterfrozenptr2-batch.md)（**手测 OK** · 子集）
D489 Mem-R 按址统计有条件行对Ⅱ + 仅未冻无指针Ⅱ：[memreadcountcondpairbymulti2-filterunfrozennoptr2-batch.md](memreadcountcondpairbymulti2-filterunfrozennoptr2-batch.md)（**手测 OK** · 子集）
D490 Soft 按址统计有条件址Ⅳ + 仅有备注有组Ⅱ：[softcountcondaddrbymulti4-filtergroupdesc2-batch.md](softcountcondaddrbymulti4-filtergroupdesc2-batch.md)（**手测 OK** · 子集）
D491 HW-W 按址复制有条件行对Ⅲ + 仅无备注无组Ⅱ：[hwwritecopycondpairbymulti3-filterungroupnodesc2-batch.md](hwwritecopycondpairbymulti3-filterungroupnodesc2-batch.md)（**手测 OK** · 子集）
D492 Soft 按址统计无条件址Ⅲ + 冻全部有组无备注：[softcountuncondaddrbymulti3-freezegroupnodesc-batch.md](softcountuncondaddrbymulti3-freezegroupnodesc-batch.md)（**手测 OK** · 子集）
D493 HW 按址统计无条件址Ⅲ + 解冻全部无组有备注：[hwcountuncondaddrbymulti3-unfreezeungroupdesc-batch.md](hwcountuncondaddrbymulti3-unfreezeungroupdesc-batch.md)（**手测 OK** · 子集）
D494 Mem 按址统计无条件址Ⅲ + 冻全部有指针无组：[memcountuncondaddrbymulti3-freezeptrungroup-batch.md](memcountuncondaddrbymulti3-freezeptrungroup-batch.md)（**手测 OK** · 子集）
D495 Soft 按址复制无条件址Ⅲ + 解冻全部无指针有组：[softcopyuncondaddrbymulti3-unfreezenoptrgroup-batch.md](softcopyuncondaddrbymulti3-unfreezenoptrgroup-batch.md)（**手测 OK** · 子集）
D496 HW 按址复制无条件址Ⅲ + 冻全部有指针无备注：[hwcopyuncondaddrbymulti3-freezeptrnodesc-batch.md](hwcopyuncondaddrbymulti3-freezeptrnodesc-batch.md)（**手测 OK** · 子集）
D497 Mem 按址复制无条件址Ⅲ + 解冻全部无指针有备注：[memcopyuncondaddrbymulti3-unfreezenoptrdesc-batch.md](memcopyuncondaddrbymulti3-unfreezenoptrdesc-batch.md)（**手测 OK** · 子集）
D498 HW-W 按址导出无条件址Ⅲ + 删除冻且有指针：[hwwriteexportuncondaddrbymulti3-rmfrozenptr-batch.md](hwwriteexportuncondaddrbymulti3-rmfrozenptr-batch.md)（**手测 OK** · 子集）
D499 Mem-R 按址导出无条件址Ⅲ + 删除未冻无指针：[memreadexportuncondaddrbymulti3-rmunfrozennoptr-batch.md](memreadexportuncondaddrbymulti3-rmunfrozennoptr-batch.md)（**手测 OK** · 子集）
D500 Mem-X 按址导出无条件址Ⅲ + 删除冻且无指针：[memexecexportuncondaddrbymulti3-rmfrozennoptr-batch.md](memexecexportuncondaddrbymulti3-rmfrozennoptr-batch.md)（**手测 OK** · 子集）
D501 HW-W 按址统计无条件行对Ⅲ + 删除未冻有指针：[hwwritecountuncondpairbymulti3-rmunfrozenptr-batch.md](hwwritecountuncondpairbymulti3-rmunfrozenptr-batch.md)（**手测 OK** · 子集）
D502 Mem-R 按址统计无条件行对Ⅲ + 有组统一备注 gdesc：[memreadcountuncondpairbymulti3-setdescgroup-batch.md](memreadcountuncondpairbymulti3-setdescgroup-batch.md)（**手测 OK** · 子集）
D503 Mem-X 按址统计无条件行对Ⅲ + 无组统一备注 ugdesc：[memexeccountuncondpairbymulti3-setdescungroup-batch.md](memexeccountuncondpairbymulti3-setdescungroup-batch.md)（**手测 OK** · 子集）
D504 Soft 按址导出无条件行对Ⅳ + 有备注统一分组 ddgrp：[softexportuncondpairbymulti4-setgroupdesc-batch.md](softexportuncondpairbymulti4-setgroupdesc-batch.md)（**手测 OK** · 子集）
D505 HW 按址导出无条件行对Ⅳ + 无备注统一分组 ndgrp：[hwexportuncondpairbymulti4-setgroupnodesc-batch.md](hwexportuncondpairbymulti4-setgroupnodesc-batch.md)（**手测 OK** · 子集）
D506 Mem 按址导出无条件行对Ⅳ + 冻行统一备注 fdesc2：[memexportuncondpairbymulti4-setdescfrozen2-batch.md](memexportuncondpairbymulti4-setdescfrozen2-batch.md)（**手测 OK** · 子集）
D507 HW-W 按址复制无条件址Ⅲ + 未冻统一备注 ufdesc2：[hwwritecopyuncondaddrbymulti3-setdescunfrozen2-batch.md](hwwritecopyuncondaddrbymulti3-setdescunfrozen2-batch.md)（**手测 OK** · 子集）
D508 Mem-R 按址复制无条件址Ⅲ + 冻行统一分组 fgrp2：[memreadcopyuncondaddrbymulti3-setgroupfrozen2-batch.md](memreadcopyuncondaddrbymulti3-setgroupfrozen2-batch.md)（**手测 OK** · 子集）
D509 Mem-X 按址复制无条件址Ⅲ + 未冻统一分组 ufgrp2：[memexeccopyuncondaddrbymulti3-setgroupunfrozen2-batch.md](memexeccopyuncondaddrbymulti3-setgroupunfrozen2-batch.md)（**手测 OK** · 子集）
D510 Soft 按址复制有条件址Ⅲ + 清空有组备注：[softcopycondaddrbymulti3-cleardescgroup-batch.md](softcopycondaddrbymulti3-cleardescgroup-batch.md)（**手测 OK** · 子集）
D511 HW 按址复制有条件址Ⅲ + 清空无组备注：[hwcopycondaddrbymulti3-cleardescungroup-batch.md](hwcopycondaddrbymulti3-cleardescungroup-batch.md)（**手测 OK** · 子集）
D512 Mem 按址复制有条件址Ⅲ + 清空有备注分组：[memcopycondaddrbymulti3-cleargroupdesc-batch.md](memcopycondaddrbymulti3-cleargroupdesc-batch.md)（**手测 OK** · 子集）
D513 Soft 按址统计有条件行对Ⅴ + 清空无备注分组：[softcountcondpairbymulti5-cleargroupnodesc-batch.md](softcountcondpairbymulti5-cleargroupnodesc-batch.md)（**手测 OK** · 子集）
D514 HW 按址统计有条件行对Ⅴ + 删除有组有备注：[hwcountcondpairbymulti5-rmgroupdesc-batch.md](hwcountcondpairbymulti5-rmgroupdesc-batch.md)（**手测 OK** · 子集）
D515 Mem 按址统计有条件行对Ⅴ + 删除无组无备注：[memcountcondpairbymulti5-rmungroupnodesc-batch.md](memcountcondpairbymulti5-rmungroupnodesc-batch.md)（**手测 OK** · 子集）
D516 Soft 按址导出有条件址Ⅲ + 删除有组无备注：[softexportcondaddrbymulti3-rmgroupnodesc-batch.md](softexportcondaddrbymulti3-rmgroupnodesc-batch.md)（**手测 OK** · 子集）
D517 HW 按址导出有条件址Ⅲ + 删除无组有备注：[hwexportcondaddrbymulti3-rmungroupdesc-batch.md](hwexportcondaddrbymulti3-rmungroupdesc-batch.md)（**手测 OK** · 子集）
D518 Mem 按址导出有条件址Ⅲ + 导出冻且有组址Ⅲ：[memexportcondaddrbymulti3-exportfrozengroupaddrs3-batch.md](memexportcondaddrbymulti3-exportfrozengroupaddrs3-batch.md)（**手测 OK** · 子集）
D519 HW-W 按址复制无条件行对Ⅲ + 复制未冻无组址Ⅲ：[hwwritecopyuncondpairbymulti3-copyunfrozenungroupaddrs3-batch.md](hwwritecopyuncondpairbymulti3-copyunfrozenungroupaddrs3-batch.md)（**手测 OK** · 子集）
D520 Mem-R 按址复制无条件行对Ⅲ + 导出冻且有备注行Ⅲ：[memreadcopyuncondpairbymulti3-exportfrozendescrows3-batch.md](memreadcopyuncondpairbymulti3-exportfrozendescrows3-batch.md)（**手测 OK** · 子集）
D521 Mem-X 按址复制无条件行对Ⅲ + 复制未冻无备注行Ⅲ：[memexeccopyuncondpairbymulti3-copyunfrozennodescrows3-batch.md](memexeccopyuncondpairbymulti3-copyunfrozennodescrows3-batch.md)（**手测 OK** · 子集）
D522 HW-W 按址导出无条件行对Ⅲ + 导出有指针有组行：[hwwriteexportuncondpairbymulti3-exportptrgrouprows-batch.md](hwwriteexportuncondpairbymulti3-exportptrgrouprows-batch.md)（**手测 OK** · 子集）
D523 Mem-R 按址导出无条件行对Ⅲ + 复制无指针无组行：[memreadexportuncondpairbymulti3-copynoptrungrouprows-batch.md](memreadexportuncondpairbymulti3-copynoptrungrouprows-batch.md)（**手测 OK** · 子集）
D524 Mem-X 按址导出无条件行对Ⅲ + 导出有指针有备注址：[memexecexportuncondpairbymulti3-exportptrdescaddrs-batch.md](memexecexportuncondpairbymulti3-exportptrdescaddrs-batch.md)（**手测 OK** · 子集）
D525 HW-W 按址统计有条件行对Ⅲ + 复制无指针无备注址：[hwwritecountcondpairbymulti3-copynoptrnodescaddrs-batch.md](hwwritecountcondpairbymulti3-copynoptrnodescaddrs-batch.md)（**手测 OK** · 子集）
D526 Mem-X 按址统计有条件行对Ⅲ + 仅冻Ⅲ：[memexeccountcondpairbymulti3-filterfrozen3-batch.md](memexeccountcondpairbymulti3-filterfrozen3-batch.md)（**手测 OK** · 子集）
D527 Mem-R 按址统计有条件行对Ⅲ + 仅未冻Ⅲ：[memreadcountcondpairbymulti3-filterunfrozen3-batch.md](memreadcountcondpairbymulti3-filterunfrozen3-batch.md)（**手测 OK** · 子集）
D528 Soft 按址导出有条件行对Ⅴ + 仅有组Ⅲ：[softexportcondpairbymulti5-filtergroup3-batch.md](softexportcondpairbymulti5-filtergroup3-batch.md)（**手测 OK** · 子集）
D529 HW 按址导出有条件行对Ⅴ + 仅无组Ⅲ：[hwexportcondpairbymulti5-filterungroup3-batch.md](hwexportcondpairbymulti5-filterungroup3-batch.md)（**手测 OK** · 子集）
D530 Mem 按址导出有条件行对Ⅴ + 仅有备注Ⅲ：[memexportcondpairbymulti5-filterdesc3-batch.md](memexportcondpairbymulti5-filterdesc3-batch.md)（**手测 OK** · 子集）
D531 Soft 按址复制有条件行对Ⅴ + 仅无备注Ⅲ：[softcopycondpairbymulti5-filternodesc3-batch.md](softcopycondpairbymulti5-filternodesc3-batch.md)（**手测 OK** · 子集）
D532 HW 按址复制有条件行对Ⅴ + 仅有指针Ⅲ：[hwcopycondpairbymulti5-filterptr3-batch.md](hwcopycondpairbymulti5-filterptr3-batch.md)（**手测 OK** · 子集）
D533 Mem 按址复制有条件行对Ⅴ + 仅无指针Ⅲ：[memcopycondpairbymulti5-filternoptr3-batch.md](memcopycondpairbymulti5-filternoptr3-batch.md)（**手测 OK** · 子集）
D534 HW-W 按址复制有条件行对Ⅳ + 仅冻且有组Ⅲ：[hwwritecopycondpairbymulti4-filterfrozengroup3-batch.md](hwwritecopycondpairbymulti4-filterfrozengroup3-batch.md)（**手测 OK** · 子集）
D535 Mem-R 按址复制有条件行对Ⅳ + 仅未冻无组Ⅲ：[memreadcopycondpairbymulti4-filterunfrozenungroup3-batch.md](memreadcopycondpairbymulti4-filterunfrozenungroup3-batch.md)（**手测 OK** · 子集）
D536 Mem-X 按址复制有条件行对Ⅳ + 仅有备注有指针Ⅲ：[memexeccopycondpairbymulti4-filterdescptr3-batch.md](memexeccopycondpairbymulti4-filterdescptr3-batch.md)（**手测 OK** · 子集）
D537 Soft 按址统计有条件址Ⅴ + 仅无备注无指针Ⅲ：[softcountcondaddrbymulti5-filternodescnoptr3-batch.md](softcountcondaddrbymulti5-filternodescnoptr3-batch.md)（**手测 OK** · 子集）
D538 HW-W 按址统计有条件址Ⅲ + 仅冻且无指针Ⅲ：[hwwritecountcondaddrbymulti3-filterfrozennoptr3-batch.md](hwwritecountcondaddrbymulti3-filterfrozennoptr3-batch.md)（**手测 OK** · 子集）
D539 Mem-R 按址统计有条件址Ⅲ + 仅未冻有指针Ⅲ：[memreadcountcondaddrbymulti3-filterunfrozenptr3-batch.md](memreadcountcondaddrbymulti3-filterunfrozenptr3-batch.md)（**手测 OK** · 子集）
D540 Mem-X 按址统计有条件址Ⅲ + 仅有组有指针Ⅲ：[memexeccountcondaddrbymulti3-filtergroupptr3-batch.md](memexeccountcondaddrbymulti3-filtergroupptr3-batch.md)（**手测 OK** · 子集）
D541 Soft 按址导出无条件址Ⅳ + 仅无组无指针Ⅲ：[softexportuncondaddrbymulti4-filterungroupnoptr3-batch.md](softexportuncondaddrbymulti4-filterungroupnoptr3-batch.md)（**手测 OK** · 子集）

D-av360 | 360/杀软误报：根因偏 Titan `DLLLoader64_*` + 调试写内存（约 D50/D52/D76）；优化=白名单/签名/误报通道；**低优先 · 不挡加厚** | open · **低优先** | [av-false-positive-360.md](av-false-positive-360.md) · 用户 2026-12-13 |
| D-doc-rules | 文档规则 SSOT：done≠宿主全集 + 对照表强制；聊天同步须落盘 | done | [doc-writing-rules.md](doc-writing-rules.md) · `.cursor/rules/novuslab-doc-rules.mdc` · 用户 2026-12-13 |
| P-cond-help | 条件语法帮助（薄窗） | done | 并入 D64 ★C · [debug-next-batch.md](debug-next-batch.md) |

闸 2 排版：[product-shell-wireframe.md](product-shell-wireframe.md)  
M0：[milestone-M0.md](milestone-M0.md)  
壳骨架：[`../NovusLab/`](../NovusLab/)（Qt+MSVC；D49/D50 已接核心过渡；外进程终态仍 D21/D28）  
换机环境：[cross-machine-novuslab.md](cross-machine-novuslab.md) · `NovusLab/scripts/init-env.ps1` + `build.ps1`  
核心技术索引：[core-tech-doc-index.md](core-tech-doc-index.md)（防漏）  
G1/G2/G3：[core-tech-novus-debug.md](core-tech-novus-debug.md) · [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md) · [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md)  
会话契约/坑：[novuslab-session-contract.md](novuslab-session-contract.md)  
能力线总图：[novuslab-capability-lines.md](novuslab-capability-lines.md)（D38）  
L-调试：[line-L-debug.md](line-L-debug.md)（D39–D41）  
L-扫描表：[line-L-scan.md](line-L-scan.md)（D45–D51）  
扫核冒烟：[scan-core-smoke.md](scan-core-smoke.md)（D48）  
换假桩接线：[scan-stub-replace.md](scan-stub-replace.md)（D49）  
调试接壳：[debug-shell-wire.md](debug-shell-wire.md)（D50）  
NextScan 核刀：[next-scan-core.md](next-scan-core.md)（D51 · **手测 OK**）  
地址表：[address-table-wire.md](address-table-wire.md)（D52 · **手测 OK**）  
StepOver 加厚：[debug-step-over.md](debug-step-over.md)（D53 · **手测 OK**）  
简单断点：[debug-simple-bp.md](debug-simple-bp.md)（D54 · **手测 OK**）  
Init 打开调试：[debug-init.md](debug-init.md)（D55 · **手测 OK**）  
StepInto：[debug-step-into.md](debug-step-into.md)（D56 · **手测 OK**）  
条件断点：[debug-cond-bp.md](debug-cond-bp.md)（D57 ★C · **手测 OK**）  
硬件断点：[debug-hw-bp.md](debug-hw-bp.md)（D58 ★A · **手测 OK**）  
写硬件断点：[debug-hw-write.md](debug-hw-write.md)（D59 ★A · **手测 OK**）  
内存断点：[debug-mem-bp.md](debug-mem-bp.md)（D60 ★A · **手测 OK**）  
DLL Init：[debug-dll-init.md](debug-dll-init.md)（D61 ★A · **手测 OK**）  
内存读/执行断：[debug-mem-read.md](debug-mem-read.md)（D62 ★A · **手测 OK**）  
写 HW size：[debug-hw-size.md](debug-hw-size.md)（D63 ★A · **手测 OK**）  
D64 同批：[debug-next-batch.md](debug-next-batch.md)（A–F · **手测 OK**）  
D65 扫+API：[debug-scan-api-batch.md](debug-scan-api-batch.md)（A+B · **手测 OK**）  
D66 Trace+指针：[debug-trace-ptr.md](debug-trace-ptr.md)（C+D · **手测 OK** · 子集）  
D67 停住上下文：[debug-context-batch.md](debug-context-batch.md)（模块/线程/栈 · **手测 OK** · 子集）  
D68 Map+Dump：[debug-memview-batch.md](debug-memview-batch.md)（**手测 OK** · 子集）  
D69 表宽+AOB：[scan-table-aob-batch.md](scan-table-aob-batch.md)（**手测 OK** · 子集）  
D70 未知+增减：[scan-unknown-delta-batch.md](scan-unknown-delta-batch.md)（**手测 OK** · 子集）  
D71 存盘+二层指针：[scan-persist-ptr2-batch.md](scan-persist-ptr2-batch.md)（**手测 OK** · 子集）  
D72 切线程+栈：[debug-thread-stack-batch.md](debug-thread-stack-batch.md)（**手测 OK** · 子集）  
D73 字符串+分组：[scan-string-group-batch.md](scan-string-group-batch.md)（**手测 OK** · 子集）  
D74 线程挂起+CIP：[debug-thread-ctrl-batch.md](debug-thread-ctrl-batch.md)（**手测 OK** · 子集）  
D75 区间+Float：[scan-between-float-batch.md](scan-between-float-batch.md)（**手测 OK** · 子集）  
D76 模糊串+比较：[scan-fuzzy-cmp-batch.md](scan-fuzzy-cmp-batch.md)（**手测 OK** · 子集）  
D77 真.CT+分组树：[scan-ct-grouptree-batch.md](scan-ct-grouptree-batch.md)（**手测 OK** · 子集）  
D78 Double+通配：[scan-double-wildcard-batch.md](scan-double-wildcard-batch.md)（**手测 OK** · 子集）  
D79 三层指针+增减量：[scan-ptr3-delta-batch.md](scan-ptr3-delta-batch.md)（**手测 OK** · 子集）  
D80 舍入+分组折叠：[scan-round-fold-batch.md](scan-round-fold-batch.md)（**手测 OK** · 子集）  
D81 拖拽改组+%增减：[scan-drag-pct-batch.md](scan-drag-pct-batch.md)（**手测 OK** · 子集）  
D82 薄 exprfunc+Trace regs：[debug-expr-trace-batch.md](debug-expr-trace-batch.md)（**手测 OK** · 子集）  
D83 字符串正则+薄 dis.*：[scan-regex-dis-batch.md](scan-regex-dis-batch.md)（**手测 OK** · 子集）  
D84 薄 AA+UTF-16 正则：[scan-aa-utf16re-batch.md](scan-aa-utf16re-batch.md)（**手测 OK** · 子集）  
D85 四层指针+Trace 导出：[scan-ptr4-trace-batch.md](scan-ptr4-trace-batch.md)（**手测 OK** · 子集）  
D86 AA+dis 加厚：[scan-aa-dis-batch.md](scan-aa-dis-batch.md)（**手测 OK** · 子集）  
D87 mem.*+薄 Path：[debug-mem-path-batch.md](debug-mem-path-batch.md)（**手测 OK** · 子集）  
D88 AA aobscan+dis：[scan-aob-dis-batch.md](scan-aob-dis-batch.md)（**手测 OK** · 子集）  
D89 AOB模块+Dump：[scan-dump-batch.md](scan-dump-batch.md)（**手测 OK** · 子集）  
D90 mem串+aobreplace：[mem-aobreplace-batch.md](mem-aobreplace-batch.md)（**手测 OK** · 子集）  
D91 位数窗+dis.op：[scan-floatdigits-disop-batch.md](scan-floatdigits-disop-batch.md)（**手测 OK** · 子集）  
D92 表子项+写串：[table-memwrite-batch.md](table-memwrite-batch.md)（**手测 OK** · 子集）  
D93 指针跟随+aobmod：[table-ptr-aobmod-batch.md](table-ptr-aobmod-batch.md)（**手测 OK** · 子集）  
D94 指针入表+sym：[ptr-sym-batch.md](ptr-sym-batch.md)（**手测 OK** · 子集）  
D95 日志导出+Path 薄：[log-path-auto-batch.md](log-path-auto-batch.md)（**手测 OK** · 子集）  
D96 Dump写回+备注：[dump-desc-batch.md](dump-desc-batch.md)（**手测 OK** · 子集）  
D97 mem.write+ThinAa：[memwrite-aa-mnem-batch.md](memwrite-aa-mnem-batch.md)（**手测 OK** · 子集）  
D98 sym.fromname+结果滤：[symfrom-filter-batch.md](symfrom-filter-batch.md)（**手测 OK** · 子集）  
D99 日志滤+表刷新：[log-table-refresh-batch.md](log-table-refresh-batch.md)（**手测 OK** · 子集）  
D100 导出表+Dump此址：[exports-tabledump-batch.md](exports-tabledump-batch.md)（**手测 OK** · 子集）  
D101 改寄存器+指针链：[reg-ptrchain-batch.md](reg-ptrchain-batch.md)（**手测 OK** · 子集）  
D102 导出BP+表过滤：[exportbp-tablefilter-batch.md](exportbp-tablefilter-batch.md)（**手测 OK** · 子集）  
D103 Map滤/Dump+复制址：[memmap-copyaddr-batch.md](memmap-copyaddr-batch.md)（**手测 OK** · 子集）  
D104 BP过滤+全冻/全解：[bpfilter-freezeall-batch.md](bpfilter-freezeall-batch.md)（**手测 OK** · 子集）  
D105 清空断点+清空表：[clearbp-cleartable-batch.md](clearbp-cleartable-batch.md)（**手测 OK** · 子集）  
D106 模块过滤+仅冻：[modfilter-frozenonly-batch.md](modfilter-frozenonly-batch.md)（**手测 OK** · 子集）  
D107 导出断点+导出表文本：[exportbp-exporttable-batch.md](exportbp-exporttable-batch.md)（**手测 OK** · 子集）  
D108 线程过滤+批量复制址：[thrfilter-copyresults-batch.md](thrfilter-copyresults-batch.md)（**手测 OK** · 子集）  
D109 复制CIP+全部入表：[copycip-addall-batch.md](copycip-addall-batch.md)（**手测 OK** · 子集）  
D110 导出栈+粘贴址：[exportstack-pasteaddr-batch.md](exportstack-pasteaddr-batch.md)（**手测 OK** · 子集）  
D111 导出模块+删冻行：[exportmod-delfrozen-batch.md](exportmod-delfrozen-batch.md)（**手测 OK** · 子集）  
D112 导出Map+清空结果：[exportmap-clearresults-batch.md](exportmap-clearresults-batch.md)（**手测 OK** · 子集）  
D113 粘贴SoftBP+导出结果：[pastesoft-exportresults-batch.md](pastesoft-exportresults-batch.md)（**手测 OK** · 子集）  
D114 导出线程+复制表行：[exportthr-copytablerow-batch.md](exportthr-copytablerow-batch.md)（**手测 OK** · 子集）  
D115 反汇跳转+再加入：[gotodisasm-duprow-batch.md](gotodisasm-duprow-batch.md)（**手测 OK** · 子集）  
D116 导出寄存器+删未冻：[exportregs-rmunfrozen-batch.md](exportregs-rmunfrozen-batch.md)（**手测 OK** · 子集）  
D117 回到CIP+导出冻行：[returncip-exportfrozen-batch.md](returncip-exportfrozen-batch.md)（**手测 OK** · 子集）  
D118 导出Dump+粘贴备注：[exportdump-pastedesc-batch.md](exportdump-pastedesc-batch.md)（**手测 OK** · 子集）  
D119 CIP SoftBP+复制冻址：[softcip-copyfrozen-batch.md](softcip-copyfrozen-batch.md)（**手测 OK** · 子集）  
D120 导出栈+全折/全展：[exportstack-foldall-batch.md](exportstack-foldall-batch.md)（**手测 OK** · 子集）  
D121 导出Graph+清分组：[exportgraph-cleargroups-batch.md](exportgraph-cleargroups-batch.md)（**手测 OK** · 子集）  
D122 复制断点址+表统计：[copybpaddr-tablestats-batch.md](copybpaddr-tablestats-batch.md)（**手测 OK** · 子集）  
D123 导出Source+清备注：[exportsrc-cleardesc-batch.md](exportsrc-cleardesc-batch.md)（**手测 OK** · 子集）  
D124 复制Graph+导出未冻：[copygraph-exportunfrozen-batch.md](copygraph-exportunfrozen-batch.md)（**手测 OK** · 子集）  
D125 复制调用栈+复制未冻址：[copycallstack-copyunfrozen-batch.md](copycallstack-copyunfrozen-batch.md)（**手测 OK** · 子集）  
D126 复制寄存器+复制全部表址：[copyregs-copyalltable-batch.md](copyregs-copyalltable-batch.md)（**手测 OK** · 子集）  
D127 复制Map+粘贴分组：[copymap-pastegroup-batch.md](copymap-pastegroup-batch.md)（**手测 OK** · 子集）  
D128 复制模块+导出有备注行：[copymod-exportdesc-batch.md](copymod-exportdesc-batch.md)（**手测 OK** · 子集）  
D129 复制线程+导出有分组行：[copythr-exportgrouped-batch.md](copythr-exportgrouped-batch.md)（**手测 OK** · 子集）  
D130 复制Dump+复制分组名：[copydump-copygroups-batch.md](copydump-copygroups-batch.md)（**手测 OK** · 子集）  
D131 复制栈+导出无分组行：[copystack-exportungrouped-batch.md](copystack-exportungrouped-batch.md)（**手测 OK** · 子集）  
D132 复制Source+复制有备注址：[copysrc-copydescaddr-batch.md](copysrc-copydescaddr-batch.md)（**手测 OK** · 子集）  
D133 复制反汇+复制有分组址：[copydisasm-copygroupedaddr-batch.md](copydisasm-copygroupedaddr-batch.md)（**手测 OK** · 子集）  
D134 复制Trace+复制日志：[copytrace-copylog-batch.md](copytrace-copylog-batch.md)（**手测 OK** · 子集）  
D135 复制断点列表+删无备注行：[copybp-rmnodesc-batch.md](copybp-rmnodesc-batch.md)（**手测 OK** · 子集）  
D136 复制导出表+结果统计：[copyexports-resultstats-batch.md](copyexports-resultstats-batch.md)（**手测 OK** · 子集）  
D137 复制Soft断点+备注统计：[copysoftbp-descstats-batch.md](copysoftbp-descstats-batch.md)（**手测 OK** · 子集）  
D138 复制HW断点+反转冻结：[copyhwbp-invertfreeze-batch.md](copyhwbp-invertfreeze-batch.md)（**手测 OK** · 子集）  
D139 复制Mem断点+删无分组行：[copymembp-rmungrouped-batch.md](copymembp-rmungrouped-batch.md)（**手测 OK** · 子集）  
D140 断点分类统计+分组统计：[bpstats-groupstats-batch.md](bpstats-groupstats-batch.md)（**手测 OK** · 子集）  
D141 复制有条件断点+复制无分组址：[copycondbp-copyungrouped-batch.md](copycondbp-copyungrouped-batch.md)（**手测 OK** · 子集）  
D142 条件断点统计+复制有组有备注址：[condbpstats-copyboth-batch.md](condbpstats-copyboth-batch.md)（**手测 OK** · 子集）  
D143 复制无条件断点+复制无备注址：[copyuncondbp-copynodesc-batch.md](copyuncondbp-copynodesc-batch.md)（**手测 OK** · 子集）  
D144 仅有条件+仅无分组：[condonly-ungroupedonly-batch.md](condonly-ungroupedonly-batch.md)（**手测 OK** · 子集）  
D145 导出Soft断点+导出无备注行：[exportsoftbp-exportnodesc-batch.md](exportsoftbp-exportnodesc-batch.md)（**手测 OK** · 子集）  
D146 仅Soft+仅有备注：[softonly-desconly-batch.md](softonly-desconly-batch.md)（**手测 OK** · 子集）  
D147 导出HW断点+导出有组有备注行：[exporthwbp-exportboth-batch.md](exporthwbp-exportboth-batch.md)（**手测 OK** · 子集）  
D148 仅HW+仅有分组：[hwonly-groupedonly-batch.md](hwonly-groupedonly-batch.md)（**手测 OK** · 子集）  
D149 导出Mem断点+仅未冻：[exportmembp-unfrozenonly-batch.md](exportmembp-unfrozenonly-batch.md)（**手测 OK** · 子集）  
D150 仅Mem+导出有组无备注行：[memonly-exportgroupnodesc-batch.md](memonly-exportgroupnodesc-batch.md)（**手测 OK** · 子集）  
D151 清除全部条件+仅无备注：[clearcond-nodesconly-batch.md](clearcond-nodesconly-batch.md)（**手测 OK** · 子集）  
D152 导出无条件断点+导出无组有备注行：[exportuncond-exportungroupdesc-batch.md](exportuncond-exportungroupdesc-batch.md)（**手测 OK** · 子集）  
D153 导出有条件断点+导出无组无备注行：[exportcond-exportungroupnodesc-batch.md](exportcond-exportungroupnodesc-batch.md)（**手测 OK** · 子集）  
D154 仅无条件+复制有组无备注址：[uncondonly-copygroupnodesc-batch.md](uncondonly-copygroupnodesc-batch.md)（**手测 OK** · 子集）  
D155 复制Soft断点址+复制无组有备注址：[copysoftaddr-copyungroupdesc-batch.md](copysoftaddr-copyungroupdesc-batch.md)（**手测 OK** · 子集）  
D156 复制HW断点址+复制无组无备注址：[copyhwaddr-copyungroupnodesc-batch.md](copyhwaddr-copyungroupnodesc-batch.md)（**手测 OK** · 子集）  
D157 复制Mem断点址+复制冻且有组址：[copymemaddr-copyfrozengroup-batch.md](copymemaddr-copyfrozengroup-batch.md)（**手测 OK** · 子集）  
D158 粘贴条件+仅指针基：[pastecond-ptronly-batch.md](pastecond-ptronly-batch.md)（**手测 OK** · 子集）  
D159 复制选中条件+复制冻且有备注址：[copycond-copyfrozendesc-batch.md](copycond-copyfrozendesc-batch.md)（**手测 OK** · 子集；断点钮网格）  
D160 跳转选中断点+仅冻且有组：[gotobp-frozengrouponly-batch.md](gotobp-frozengrouponly-batch.md)（**手测 OK** · 子集）  
D161 清除选中条件+复制未冻且有组址：[clearselcond-copyunfrozengroup-batch.md](clearselcond-copyunfrozengroup-batch.md)（**手测 OK** · 子集）  
D162 导出Soft断点址+仅冻且有备注：[exportsoftaddr-frozendesconly-batch.md](exportsoftaddr-frozendesconly-batch.md)（**手测 OK** · 子集）  
D163 导出HW断点址+复制未冻且有备注址：[exporthwaddr-copyunfrozendesc-batch.md](exporthwaddr-copyunfrozendesc-batch.md)（**手测 OK** · 子集）  
D164 导出Mem断点址+仅未冻且有组：[exportmemaddr-unfrozengrouponly-batch.md](exportmemaddr-unfrozengrouponly-batch.md)（**手测 OK** · 子集）  
D165 复制选中断点址+仅未冻且有备注：[copyselbpaddr-unfrozendesconly-batch.md](copyselbpaddr-unfrozendesconly-batch.md)（**手测 OK** · 子集）  
D166 粘贴HW执行断+复制冻且有指针址：[pastehwbp-copyfrozenptr-batch.md](pastehwbp-copyfrozenptr-batch.md)（**手测 OK** · 子集）  
D167 粘贴HW写断+仅冻且有指针：[pastehwwrite-frozenptronly-batch.md](pastehwwrite-frozenptronly-batch.md)（**手测 OK** · 子集）  
D168 粘贴Mem写断+复制未冻且有指针址：[pastememwrite-copyunfrozenptr-batch.md](pastememwrite-copyunfrozenptr-batch.md)（**手测 OK** · 子集）  
D169 粘贴Mem读断+仅未冻且有指针：[pastememread-unfrozenptronly-batch.md](pastememread-unfrozenptronly-batch.md)（**手测 OK** · 子集）  
D170 粘贴Mem执行断+复制有组且有指针址：[pastememexec-copygroupptr-batch.md](pastememexec-copygroupptr-batch.md)（**手测 OK** · 子集）  
D171 清空Soft断点+仅有组且有指针：[clearsoftbp-groupptronly-batch.md](clearsoftbp-groupptronly-batch.md)（**手测 OK** · 子集）  
D172 清空HW断点+复制备注且有指针址：[clearhwbp-copydescptr-batch.md](clearhwbp-copydescptr-batch.md)（**手测 OK** · 子集）  
D173 清空Mem断点+仅有备注且有指针：[clearmembp-descptronly-batch.md](clearmembp-descptronly-batch.md)（**手测 OK** · 子集）  
D174 清除Soft条件+复制无组且有指针址：[clearsoftcond-copyungroupptr-batch.md](clearsoftcond-copyungroupptr-batch.md)（**手测 OK** · 子集）  
D175 清除HW条件+仅无组且有指针：[clearhwcond-ungroupptronly-batch.md](clearhwcond-ungroupptronly-batch.md)（**手测 OK** · 子集）  
D176 清除Mem条件+导出有组且有指针行：[clearmemcond-exportgroupptr-batch.md](clearmemcond-exportgroupptr-batch.md)（**手测 OK** · 子集）  
D177 复制Soft有条件断点址+导出无组且有指针行：[copysoftcondaddr-exportungroupptr-batch.md](copysoftcondaddr-exportungroupptr-batch.md)（**手测 OK** · 子集）  
D178 复制HW有条件断点址+导出有备注且有指针行：[copyhwcondaddr-exportdescptr-batch.md](copyhwcondaddr-exportdescptr-batch.md)（**手测 OK** · 子集）  
D179 复制Mem有条件断点址+导出冻且有指针行：[copymemcondaddr-exportfrozenptr-batch.md](copymemcondaddr-exportfrozenptr-batch.md)（**手测 OK** · 子集）  
D180 复制Soft无条件断点址+导出未冻且有指针行：[copysoftuncondaddr-exportunfrozenptr-batch.md](copysoftuncondaddr-exportunfrozenptr-batch.md)（**手测 OK** · 子集）  
D181 复制HW无条件断点址+导出冻且有组行：[copyhwuncondaddr-exportfrozengroup-batch.md](copyhwuncondaddr-exportfrozengroup-batch.md)（**手测 OK** · 子集）  
D182 复制Mem无条件断点址+导出冻且有备注行：[copymemuncondaddr-exportfrozendesc-batch.md](copymemuncondaddr-exportfrozendesc-batch.md)（**手测 OK** · 子集）  
D183 导出Soft无条件断点址+导出未冻且有组行：[exportsoftuncondaddr-exportunfrozengroup-batch.md](exportsoftuncondaddr-exportunfrozengroup-batch.md)（**手测 OK** · 子集）  
D184 导出HW无条件断点址+导出未冻且有备注行：[exporthwuncondaddr-exportunfrozendesc-batch.md](exporthwuncondaddr-exportunfrozendesc-batch.md)（**手测 OK** · 子集）  
D185 导出Mem无条件断点址+导出未冻且无组行：[exportmemuncondaddr-exportunfrozenungroup-batch.md](exportmemuncondaddr-exportunfrozenungroup-batch.md)（**手测 OK** · 子集）  
D186 导出Soft有条件断点址+导出冻且无组行：[exportsoftcondaddr-exportfrozenungroup-batch.md](exportsoftcondaddr-exportfrozenungroup-batch.md)（**手测 OK** · 子集）  
D187 导出HW有条件断点址+导出未冻且无备注行：[exporthwcondaddr-exportunfrozennodesc-batch.md](exporthwcondaddr-exportunfrozennodesc-batch.md)（**手测 OK** · 子集）  
D188 导出Mem有条件断点址+导出冻且无备注行：[exportmemcondaddr-exportfrozennodesc-batch.md](exportmemcondaddr-exportfrozennodesc-batch.md)（**手测 OK** · 子集）  
D189 导出Soft有条件断点行+复制未冻且无备注址：[exportsoftcondrows-copyunfrozennodescaddr-batch.md](exportsoftcondrows-copyunfrozennodescaddr-batch.md)（**手测 OK** · 子集）  
D190 导出HW有条件断点行+复制冻且无备注址：[exporthwcondrows-copyfrozennodescaddr-batch.md](exporthwcondrows-copyfrozennodescaddr-batch.md)（**手测 OK** · 子集）  
D191 导出Mem有条件断点行+复制未冻且无组址：[exportmemcondrows-copyunfrozenungroupaddr-batch.md](exportmemcondrows-copyunfrozenungroupaddr-batch.md)（**手测 OK** · 子集）  
D192 导出Soft无条件断点行+复制冻且无组址：[exportsoftuncondrows-copyfrozenungroupaddr-batch.md](exportsoftuncondrows-copyfrozenungroupaddr-batch.md)（**手测 OK** · 子集）  
D193 导出HW无条件断点行+导出未冻且无指针行：[exporthwuncondrows-exportunfrozennoptr-batch.md](exporthwuncondrows-exportunfrozennoptr-batch.md)（**手测 OK** · 子集）  
D194 导出Mem无条件断点行+导出冻且无指针行：[exportmemuncondrows-exportfrozennoptr-batch.md](exportmemuncondrows-exportfrozennoptr-batch.md)（**手测 OK** · 子集）  
D195 复制Soft无条件断点行+复制未冻且无指针址：[copysoftuncondrows-copyunfrozennoptraddr-batch.md](copysoftuncondrows-copyunfrozennoptraddr-batch.md)（**手测 OK** · 子集）  
D196 复制HW无条件断点行+复制冻且无指针址：[copyhwuncondrows-copyfrozennoptraddr-batch.md](copyhwuncondrows-copyfrozennoptraddr-batch.md)（**手测 OK** · 子集）  
D197 复制Mem无条件断点行+仅未冻且无指针：[copymemuncondrows-unfrozennoptronly-batch.md](copymemuncondrows-unfrozennoptronly-batch.md)（**手测 OK** · 子集）  
D198 复制Soft有条件断点行+仅冻且无指针：[copysoftcondrows-frozennoptronly-batch.md](copysoftcondrows-frozennoptronly-batch.md)（**手测 OK** · 子集）  
D199 复制HW有条件断点行+仅无组且无指针：[copyhwcondrows-ungroupnoptronly-batch.md](copyhwcondrows-ungroupnoptronly-batch.md)（**手测 OK** · 子集）  
D200 复制Mem有条件断点行+仅有组且无指针：[copymemcondrows-groupnoptronly-batch.md](copymemcondrows-groupnoptronly-batch.md)（**手测 OK** · 子集）  
D201 导出Soft断点条件+仅有备注且无指针：[exportsoftcondexpr-descnoptronly-batch.md](exportsoftcondexpr-descnoptronly-batch.md)（**手测 OK** · 子集）  
D202 导出HW断点条件+仅无备注且无指针：[exporthwcondexpr-nodescnoptronly-batch.md](exporthwcondexpr-nodescnoptronly-batch.md)（**手测 OK** · 子集）  
D203 导出Mem断点条件+导出有备注且无指针行：[exportmemcondexpr-exportdescnoptr-batch.md](exportmemcondexpr-exportdescnoptr-batch.md)（**手测 OK** · 子集）  
D204 复制Soft断点条件+导出无备注且无指针行：[copysoftcondexpr-exportnodescnoptr-batch.md](copysoftcondexpr-exportnodescnoptr-batch.md)（**手测 OK** · 子集）  
D205 复制HW断点条件+复制备注且无指针址：[copyhwcondexpr-copydescnoptraddr-batch.md](copyhwcondexpr-copydescnoptraddr-batch.md)（**手测 OK** · 子集）  
D206 复制Mem断点条件+复制无备注且无指针址：[copymemcondexpr-copynodescnoptraddr-batch.md](copymemcondexpr-copynodescnoptraddr-batch.md)（**手测 OK** · 子集）  
D207 Soft条件统计+导出无组且无指针行：[softcondstats-exportungroupnoptr-batch.md](softcondstats-exportungroupnoptr-batch.md)（**手测 OK** · 子集）  
D208 HW条件统计+导出有组且无指针行：[hwcondstats-exportgroupnoptr-batch.md](hwcondstats-exportgroupnoptr-batch.md)（**手测 OK** · 子集）  
D209 Mem条件统计+复制无组且无指针址：[memcondstats-copyungroupnoptraddr-batch.md](memcondstats-copyungroupnoptraddr-batch.md)（**手测 OK** · 子集）  
D210 导出Soft条件带址+复制有组且无指针址：[exportsoftcondaddrpair-copygroupnoptraddr-batch.md](exportsoftcondaddrpair-copygroupnoptraddr-batch.md)（**手测 OK** · 子集）  
D211 导出HW条件带址+仅无备注且有指针：[exporthwcondaddrpair-nodescptronly-batch.md](exporthwcondaddrpair-nodescptronly-batch.md)（**手测 OK** · 子集）  
D212 导出Mem条件带址+复制无备注且有指针址：[exportmemcondaddrpair-copynodescptraddr-batch.md](exportmemcondaddrpair-copynodescptraddr-batch.md)（**手测 OK** · 子集）  
D213 复制Soft条件带址+导出无备注且有指针行：[copysoftcondaddrpair-exportnodescptr-batch.md](copysoftcondaddrpair-exportnodescptr-batch.md)（**手测 OK** · 子集）  
D214 复制HW条件带址+仅冻且无备注：[copyhwcondaddrpair-frozennodesconly-batch.md](copyhwcondaddrpair-frozennodesconly-batch.md)（**手测 OK** · 子集）  
D215 复制Mem条件带址+仅未冻且无备注：[copymemcondaddrpair-unfrozennodesconly-batch.md](copymemcondaddrpair-unfrozennodesconly-batch.md)（**手测 OK** · 子集）  
D216 粘贴Soft条件带址+仅冻且无组：[pastesoftcondaddrpair-frozenungrouponly-batch.md](pastesoftcondaddrpair-frozenungrouponly-batch.md)（**手测 OK** · 子集）  
D217 粘贴HW条件带址+仅未冻且无组：[pastehwcondaddrpair-unfrozenungrouponly-batch.md](pastehwcondaddrpair-unfrozenungrouponly-batch.md)（**手测 OK** · 子集）  
D218 粘贴Mem条件带址+仅有备注且有组：[pastememcondaddrpair-descgrouponly-batch.md](pastememcondaddrpair-descgrouponly-batch.md)（**手测 OK** · 子集）  
D219 粘贴并建Soft条件带址+仅无备注且有组：[pastesoftcondaddrpaircreate-nodescgrouponly-batch.md](pastesoftcondaddrpaircreate-nodescgrouponly-batch.md)（**手测 OK** · 子集）  
D220 粘贴并建HW条件带址+仅有备注且无组：[pastehwcondaddrpaircreate-descungrouponly-batch.md](pastehwcondaddrpaircreate-descungrouponly-batch.md)（**手测 OK** · 子集）  
D221 粘贴并建Mem条件带址+仅无备注且无组：[pastememcondaddrpaircreate-nodescungrouponly-batch.md](pastememcondaddrpaircreate-nodescungrouponly-batch.md)（**手测 OK** · 子集）  
D222 清除Soft条件带址+复制无备注且无组行：[clearsoftcondaddrpair-copyungroupnodescrows-batch.md](clearsoftcondaddrpair-copyungroupnodescrows-batch.md)（**手测 OK** · 子集）  
D223 清除HW条件带址+复制有备注且无组行：[clearhwcondaddrpair-copyungroupdescrows-batch.md](clearhwcondaddrpair-copyungroupdescrows-batch.md)（**手测 OK** · 子集）  
D224 清除Mem条件带址+复制无备注且有组行：[clearmemcondaddrpair-copygroupnodescrows-batch.md](clearmemcondaddrpair-copygroupnodescrows-batch.md)（**手测 OK** · 子集）  
D225 Soft条件带址统计+复制有备注且有组行：[softcondaddrstats-copygroupdescrows-batch.md](softcondaddrstats-copygroupdescrows-batch.md)（**手测 OK** · 子集）  
D226 HW条件带址统计+复制冻且无备注行：[hwcondaddrstats-copyfrozennodescrows-batch.md](hwcondaddrstats-copyfrozennodescrows-batch.md)（**手测 OK** · 子集）  
D227 Mem条件带址统计+复制未冻且无备注行：[memcondaddrstats-copyunfrozennodescrows-batch.md](memcondaddrstats-copyunfrozennodescrows-batch.md)（**手测 OK** · 子集）  
D228 Soft无条件带址统计+复制冻且有备注行：[softuncondaddrstats-copyfrozendescrows-batch.md](softuncondaddrstats-copyfrozendescrows-batch.md)（**手测 OK** · 子集）  
D229 HW无条件带址统计+复制未冻且有备注行：[hwuncondaddrstats-copyunfrozendescrows-batch.md](hwuncondaddrstats-copyunfrozendescrows-batch.md)（**手测 OK** · 子集）  
D230 Mem无条件带址统计+复制冻且有组行：[memuncondaddrstats-copyfrozengrouprows-batch.md](memuncondaddrstats-copyfrozengrouprows-batch.md)（**手测 OK** · 子集）  
D231 Soft带址统计+复制未冻且有组行：[softaddrstats-copyunfrozengrouprows-batch.md](softaddrstats-copyunfrozengrouprows-batch.md)（**手测 OK** · 子集）  
D232 HW带址统计+复制冻且无组行：[hwaddrstats-copyfrozenungrouprows-batch.md](hwaddrstats-copyfrozenungrouprows-batch.md)（**手测 OK** · 子集）  
D233 Mem带址统计+复制未冻且无组行：[memaddrstats-copyunfrozenungrouprows-batch.md](memaddrstats-copyunfrozenungrouprows-batch.md)（**手测 OK** · 子集）  
D234 Soft复制有址断点行+复制冻且有指针行：[softwithaddrrows-copyfrozenptrrows-batch.md](softwithaddrrows-copyfrozenptrrows-batch.md)（**手测 OK** · 子集）  
D235 HW复制有址断点行+复制未冻且有指针行：[hwwithaddrrows-copyunfrozenptrrows-batch.md](hwwithaddrrows-copyunfrozenptrrows-batch.md)（**手测 OK** · 子集）  
D236 Mem复制有址断点行+复制有组且有指针行：[memwithaddrrows-copygroupptrrows-batch.md](memwithaddrrows-copygroupptrrows-batch.md)（**手测 OK** · 子集）  
D237 Soft复制无址断点行+复制无组且有指针行：[softnoaddrrows-copyungroupptrrows-batch.md](softnoaddrrows-copyungroupptrrows-batch.md)（**手测 OK** · 子集）  
D238 HW复制无址断点行+复制有备注且有指针行：[hwnoaddrrows-copydescptrrows-batch.md](hwnoaddrrows-copydescptrrows-batch.md)（**手测 OK** · 子集）  
D239 Mem复制无址断点行+复制无备注且有指针行：[memnoaddrrows-copynodescptrrows-batch.md](memnoaddrrows-copynodescptrrows-batch.md)（**手测 OK** · 子集）  
D240 Soft导出有址断点行+复制冻且无指针行：[softexportwithaddr-copyfrozennoptrrows-batch.md](softexportwithaddr-copyfrozennoptrrows-batch.md)（**手测 OK** · 子集）  
D241 HW导出有址断点行+复制未冻且无指针行：[hwexportwithaddr-copyunfrozennoptrrows-batch.md](hwexportwithaddr-copyunfrozennoptrrows-batch.md)（**手测 OK** · 子集）  
D242 Mem导出有址断点行+复制有组且无指针行：[memexportwithaddr-copygroupnoptrrows-batch.md](memexportwithaddr-copygroupnoptrrows-batch.md)（**手测 OK** · 子集）  
D243 Soft导出无址断点行+复制无组且无指针行：[softexportnoaddr-copyungroupnoptrrows-batch.md](softexportnoaddr-copyungroupnoptrrows-batch.md)（**手测 OK** · 子集）  
D244 HW导出无址断点行+复制有备注且无指针行：[hwexportnoaddr-copydescnoptrrows-batch.md](hwexportnoaddr-copydescnoptrrows-batch.md)（**手测 OK** · 子集）  
D245 Mem导出无址断点行+复制无备注且无指针行：[memexportnoaddr-copynodescnoptrrows-batch.md](memexportnoaddr-copynodescnoptrrows-batch.md)（**手测 OK** · 子集）  
D246 Soft粘贴多址+复制无指针行：[softpastemulti-copynoptrrows-batch.md](softpastemulti-copynoptrrows-batch.md)（**手测 OK** · 子集）  
D247 HW粘贴多址+复制有指针行：[hwpastemulti-copyptrrows-batch.md](hwpastemulti-copyptrrows-batch.md)（**手测 OK** · 子集）  
D248 Mem粘贴多址+导出无指针行：[mempastemulti-exportnoptrrows-batch.md](mempastemulti-exportnoptrrows-batch.md)（**手测 OK** · 子集）  
D249 HW-W粘贴多址+导出有指针行：[hwwritepastemulti-exportptrrows-batch.md](hwwritepastemulti-exportptrrows-batch.md)（**手测 OK** · 子集）  
D250 Mem-R粘贴多址+导出有指针址：[memreadpastemulti-exportptraddrs-batch.md](memreadpastemulti-exportptraddrs-batch.md)（**手测 OK** · 子集）  
D251 Mem-X粘贴多址+复制有指针址：[memexecpastemulti-copyptraddrs-batch.md](memexecpastemulti-copyptraddrs-batch.md)（**手测 OK** · 子集）  
D252 Soft清除多址+导出无指针址：[softclearmulti-exportnoptraddrs-batch.md](softclearmulti-exportnoptraddrs-batch.md)（**手测 OK** · 子集）  
D253 HW清除多址+复制无指针址：[hwclearmulti-copynoptraddrs-batch.md](hwclearmulti-copynoptraddrs-batch.md)（**手测 OK** · 子集）  
D254 Mem清除多址+仅无指针：[memclearmulti-noptronly-batch.md](memclearmulti-noptronly-batch.md)（**手测 OK** · 子集）  
D255 HW-W清除多址+删除有指针行：[hwwriteclearmulti-rmptrrows-batch.md](hwwriteclearmulti-rmptrrows-batch.md)（**手测 OK** · 子集）  
D256 Mem-R清除多址+删除无指针行：[memreadclearmulti-rmnoptrrows-batch.md](memreadclearmulti-rmnoptrrows-batch.md)（**手测 OK** · 子集）  
D257 Mem-X清除多址+清除指针标记：[memexecclearmulti-clearptrmarks-batch.md](memexecclearmulti-clearptrmarks-batch.md)（**手测 OK** · 子集）  
D258 Soft按址复制行+全部标指针：[softcopybymulti-setallptr-batch.md](softcopybymulti-setallptr-batch.md)（**手测 OK** · 子集）  
D259 HW按址复制行+全部取消指针：[hwcopybymulti-clearallptr-batch.md](hwcopybymulti-clearallptr-batch.md)（**手测 OK** · 子集）  
D260 Mem按址复制行+指针统计：[memcopybymulti-ptrstats-batch.md](memcopybymulti-ptrstats-batch.md)（**手测 OK** · 子集）  
D261 Soft按址导出行+导出全部有效址：[softexportbymulti-exportalladdrs-batch.md](softexportbymulti-exportalladdrs-batch.md)（**手测 OK** · 子集）  
D262 HW按址导出行+冻全部有指针：[hwexportbymulti-freezeptr-batch.md](hwexportbymulti-freezeptr-batch.md)（**手测 OK** · 子集）  
D263 Mem按址导出行+解冻全部有指针：[memexportbymulti-unfreezeptr-batch.md](memexportbymulti-unfreezeptr-batch.md)（**手测 OK** · 子集）  
D264 Soft按址统计+冻全部无指针：[softstatbymulti-freezenoptr-batch.md](softstatbymulti-freezenoptr-batch.md)（**手测 OK** · 子集）  
D265 HW-W按址复制行+解冻全部无指针：[hwwritecopybymulti-unfreezenoptr-batch.md](hwwritecopybymulti-unfreezenoptr-batch.md)（**手测 OK** · 子集）  
D266 Mem-R按址复制行+指针标记取反：[memreadcopybymulti-invertptr-batch.md](memreadcopybymulti-invertptr-batch.md)（**手测 OK** · 子集）  
D267 Mem-X 按址复制行+清除有指针备注：[memexeccopybymulti-cleardescptr-batch.md](memexeccopybymulti-cleardescptr-batch.md)（**编通待手测** · 子集）  
D268 Soft 按址复制址+清除无指针备注：[softcopyaddrbymulti-cleardescnoptr-batch.md](softcopyaddrbymulti-cleardescnoptr-batch.md)（**编通待手测** · 子集）  
D269 HW 按址复制址+清除有指针分组：[hwcopyaddrbymulti-cleargroupptr-batch.md](hwcopyaddrbymulti-cleargroupptr-batch.md)（**编通待手测** · 子集）  
D270 Mem 按址复制址+清除无指针分组：[memcopyaddrbymulti-cleargroupnoptr-batch.md](memcopyaddrbymulti-cleargroupnoptr-batch.md)（**编通待手测** · 子集）  
D271 Soft 按址导出址+有指针备注统计：[softexportaddrbymulti-descptrstats-batch.md](softexportaddrbymulti-descptrstats-batch.md)（**编通待手测** · 子集）  
D272 HW 按址导出址+无指针备注统计：[hwexportaddrbymulti-descnoptrstats-batch.md](hwexportaddrbymulti-descnoptrstats-batch.md)（**编通待手测** · 子集）  
D273 Mem 按址导出址+有指针分组统计：[memexportaddrbymulti-groupptrstats-batch.md](memexportaddrbymulti-groupptrstats-batch.md)（**编通待手测** · 子集）  
D274 HW-W 按址导出行+无指针分组统计：[hwwriteexportbymulti-groupnoptrstats-batch.md](hwwriteexportbymulti-groupnoptrstats-batch.md)（**编通待手测** · 子集）  
D275 Mem-R 按址导出行+冻有备注有指针：[memreadexportbymulti-freezedescptr-batch.md](memreadexportbymulti-freezedescptr-batch.md)（**编通待手测** · 子集）  
D276 Mem-X 按址导出行+解冻有备注有指针：[memexecexportbymulti-unfreezedescptr-batch.md](memexecexportbymulti-unfreezedescptr-batch.md)（**编通待手测** · 子集）  
D277 HW-W 按址统计+冻无备注无指针：[hwwritestatbymulti-freezenodescnoptr-batch.md](hwwritestatbymulti-freezenodescnoptr-batch.md)（**编通待手测** · 子集）  
D278 Mem-R 按址统计+解冻无备注无指针：[memreadstatbymulti-unfreezenodescnoptr-batch.md](memreadstatbymulti-unfreezenodescnoptr-batch.md)（**编通待手测** · 子集）  
D279 Mem-X 按址统计+冻有组有指针：[memexecstatbymulti-freezegroupptr-batch.md](memexecstatbymulti-freezegroupptr-batch.md)（**编通待手测** · 子集）  
D280 HW-W 按址复制址+解冻有组有指针：[hwwritecopyaddrbymulti-unfreezegroupptr-batch.md](hwwritecopyaddrbymulti-unfreezegroupptr-batch.md)（**编通待手测** · 子集）  
D281 Mem-R 按址复制址+冻无组无指针：[memreadcopyaddrbymulti-freezeungroupnoptr-batch.md](memreadcopyaddrbymulti-freezeungroupnoptr-batch.md)（**编通待手测** · 子集）  
D282 Mem-X 按址复制址+解冻无组无指针：[memexeccopyaddrbymulti-unfreezeungroupnoptr-batch.md](memexeccopyaddrbymulti-unfreezeungroupnoptr-batch.md)（**编通待手测** · 子集）  
D283 Soft 按址复制有条件行+有指针统一备注：[softcopycondbymulti-setdescallptr-batch.md](softcopycondbymulti-setdescallptr-batch.md)（**编通待手测** · 子集）  
D284 HW 按址复制有条件行+无指针清空备注：[hwcopycondbymulti-cleardescallnoptr-batch.md](hwcopycondbymulti-cleardescallnoptr-batch.md)（**编通待手测** · 子集）  
D285 Mem 按址复制有条件行+导出有指针有备注址：[memcopycondbymulti-exportptrdescaddrs-batch.md](memcopycondbymulti-exportptrdescaddrs-batch.md)（**编通待手测** · 子集）  
D286 Soft 按址导出有条件行+导出无指针无备注址：[softexportcondbymulti-exportnoptrnodescaddrs-batch.md](softexportcondbymulti-exportnoptrnodescaddrs-batch.md)（**编通待手测** · 子集）  


D287 HW 按址导出有条件行+导出有指针无备注址：[hwexportcondbymulti-exportptrnodescaddrs-batch.md](hwexportcondbymulti-exportptrnodescaddrs-batch.md)（**编通待手测** · 子集）  
D288 Mem 按址导出有条件行+导出无指针有备注址：[memexportcondbymulti-exportnoptrdescaddrs-batch.md](memexportcondbymulti-exportnoptrdescaddrs-batch.md)（**编通待手测** · 子集）  
D289 HW-W 按址复制有条件行+导出有指针有组址：[hwwritecopycondbymulti-exportptrgroupaddrs-batch.md](hwwritecopycondbymulti-exportptrgroupaddrs-batch.md)（**编通待手测** · 子集）  
D290 Mem-R 按址复制有条件行+导出有指针无组址：[memreadcopycondbymulti-exportptrungroupaddrs-batch.md](memreadcopycondbymulti-exportptrungroupaddrs-batch.md)（**编通待手测** · 子集）  
D291 Mem-X 按址复制有条件行+导出无指针有组址：[memexeccopycondbymulti-exportnoptrgroupaddrs-batch.md](memexeccopycondbymulti-exportnoptrgroupaddrs-batch.md)（**编通待手测** · 子集）  
D292 Soft 按址复制无条件行+导出无指针无组址：[softcopyuncondbymulti-exportnoptrungroupaddrs-batch.md](softcopyuncondbymulti-exportnoptrungroupaddrs-batch.md)（**编通待手测** · 子集）  
D293 HW 按址复制无条件行+有指针统一分组：[hwcopyuncondbymulti-setgroupallptr-batch.md](hwcopyuncondbymulti-setgroupallptr-batch.md)（**编通待手测** · 子集）  
D294 Mem 按址复制无条件行+无指针统一分组：[memcopyuncondbymulti-setgroupallnoptr-batch.md](memcopyuncondbymulti-setgroupallnoptr-batch.md)（**编通待手测** · 子集）  
D295 Soft 按址导出无条件行+冻有备注无指针：[softexportuncondbymulti-freezedescnoptr-batch.md](softexportuncondbymulti-freezedescnoptr-batch.md)（**编通待手测** · 子集）  
D296 HW 按址导出无条件行+解冻有备注无指针：[hwexportuncondbymulti-unfreezedescnoptr-batch.md](hwexportuncondbymulti-unfreezedescnoptr-batch.md)（**编通待手测** · 子集）  
D297 Mem 按址导出无条件行+冻无备注有指针：[memexportuncondbymulti-freezenodescptr-batch.md](memexportuncondbymulti-freezenodescptr-batch.md)（**编通待手测** · 子集）  
D298 Soft 按址统计有条件+解冻无备注有指针：[softstatcondbymulti-unfreezenodescptr-batch.md](softstatcondbymulti-unfreezenodescptr-batch.md)（**编通待手测** · 子集）  
D299 HW 按址统计有条件+冻无组有指针：[hwstatcondbymulti-freezeungroupptr-batch.md](hwstatcondbymulti-freezeungroupptr-batch.md)（**编通待手测** · 子集）  
D300 Mem 按址统计有条件+解冻无组有指针：[memstatcondbymulti-unfreezeungroupptr-batch.md](memstatcondbymulti-unfreezeungroupptr-batch.md)（**编通待手测** · 子集）  
D301 Soft 按址统计无条件+冻有组无指针：[softstatuncondbymulti-freezegroupnoptr-batch.md](softstatuncondbymulti-freezegroupnoptr-batch.md)（**编通待手测** · 子集）  
D302 HW-W 按址导出有条件行+解冻有组无指针：[hwwriteexportcondbymulti-unfreezegroupnoptr-batch.md](hwwriteexportcondbymulti-unfreezegroupnoptr-batch.md)（**编通待手测** · 子集）  
D303 Mem-R 按址导出有条件行+复制有指针无备注址：[memreadexportcondbymulti-copyptrnodescaddrs-batch.md](memreadexportcondbymulti-copyptrnodescaddrs-batch.md)（**编通待手测** · 子集）  
D304 Mem-X 按址导出有条件行+复制无指针有备注址：[memexecexportcondbymulti-copynoptrdescaddrs-batch.md](memexecexportcondbymulti-copynoptrdescaddrs-batch.md)（**编通待手测** · 子集）  
D305 HW-W 按址复制无条件行+复制有指针有组址：[hwwritecopyuncondbymulti-copyptrgroupaddrs-batch.md](hwwritecopyuncondbymulti-copyptrgroupaddrs-batch.md)（**编通待手测** · 子集）  
D306 Mem-R 按址复制无条件行+复制无指针无组址：[memreadcopyuncondbymulti-copynoptrungroupaddrs-batch.md](memreadcopyuncondbymulti-copynoptrungroupaddrs-batch.md)（**编通待手测** · 子集）  
D307 Mem-X 按址复制无条件行+复制有指针无组址：[memexeccopyuncondbymulti-copyptrungroupaddrs-batch.md](memexeccopyuncondbymulti-copyptrungroupaddrs-batch.md)（**编通待手测** · 子集）  
D308 Soft 按址复制有条件址+复制无指针有组址：[softcopycondaddrbymulti-copynoptrgroupaddrs-batch.md](softcopycondaddrbymulti-copynoptrgroupaddrs-batch.md)（**编通待手测** · 子集）  
D309 HW 按址复制有条件址+有指针无备注统计：[hwcopycondaddrbymulti-ptrnodescstats-batch.md](hwcopycondaddrbymulti-ptrnodescstats-batch.md)（**编通待手测** · 子集）  
D310 Mem 按址复制有条件址+无指针有备注统计：[memcopycondaddrbymulti-noptrdescstats-batch.md](memcopycondaddrbymulti-noptrdescstats-batch.md)（**编通待手测** · 子集）  
D311 Soft 按址导出有条件址+有指针无组统计：[softexportcondaddrbymulti-ptrungroupstats-batch.md](softexportcondaddrbymulti-ptrungroupstats-batch.md)（**编通待手测** · 子集）  

D312 断点组菜单+地址表组菜单：[uigroupmenus-debugscan-batch.md](uigroupmenus-debugscan-batch.md)（**编通待手测** · 子集）  
D313 HW 按址导出有条件址+无指针有组统计：[hwexportcondaddrbymulti-groupnoptrstats-batch.md](hwexportcondaddrbymulti-groupnoptrstats-batch.md)（**编通待手测** · 子集）  
D314 Mem 按址导出有条件址+无指针无组统计：[memexportcondaddrbymulti-ungroupnoptrstats-batch.md](memexportcondaddrbymulti-ungroupnoptrstats-batch.md)（**编通待手测** · 子集）  
D315 Soft 按址复制无条件址+导出有组有备注址：[softcopyuncondaddrbymulti-exportgroupdescaddrs-batch.md](softcopyuncondaddrbymulti-exportgroupdescaddrs-batch.md)（**编通待手测** · 子集）  
D316 HW 按址复制无条件址+导出无组无备注址：[hwcopyuncondaddrbymulti-exportungroupnodescaddrs-batch.md](hwcopyuncondaddrbymulti-exportungroupnodescaddrs-batch.md)（**编通待手测** · 子集）  
D317 Mem 按址复制无条件址+复制有组无备注址：[memcopyuncondaddrbymulti-copygroupnodescaddrs-batch.md](memcopyuncondaddrbymulti-copygroupnodescaddrs-batch.md)（**编通待手测** · 子集）  
D318 Soft 按址导出无条件址+复制无组有备注址：[softexportuncondaddrbymulti-copyungroupdescaddrs-batch.md](softexportuncondaddrbymulti-copyungroupdescaddrs-batch.md)（**编通待手测** · 子集）  
D319 HW 按址导出无条件址+冻有组有备注：[hwexportuncondaddrbymulti-freezegroupdesc-batch.md](hwexportuncondaddrbymulti-freezegroupdesc-batch.md)（**编通待手测** · 子集）  
D320 Mem 按址导出无条件址+解冻有组有备注：[memexportuncondaddrbymulti-unfreezegroupdesc-batch.md](memexportuncondaddrbymulti-unfreezegroupdesc-batch.md)（**编通待手测** · 子集）  
D321 Soft 按址统计无条件址+冻无组无备注：[softstatuncondaddrbymulti-freezeungroupnodesc-batch.md](softstatuncondaddrbymulti-freezeungroupnodesc-batch.md)（**编通待手测** · 子集）  
D322 HW 按址统计无条件址+解冻无组无备注：[hwstatuncondaddrbymulti-unfreezeungroupnodesc-batch.md](hwstatuncondaddrbymulti-unfreezeungroupnodesc-batch.md)（**编通待手测** · 子集）  
D323 Mem 按址统计无条件址+冻无组有备注：[memstatuncondaddrbymulti-freezeungroupdesc-batch.md](memstatuncondaddrbymulti-freezeungroupdesc-batch.md)（**编通待手测** · 子集）  
D324 HW-W 按址统计有条件+解冻无组有备注：[hwwritestatcondbymulti-unfreezeungroupdesc-batch.md](hwwritestatcondbymulti-unfreezeungroupdesc-batch.md)（**编通待手测** · 子集）  
D325 Mem-R 按址统计有条件+冻有组无备注：[memreadstatcondbymulti-freezegroupnodesc-batch.md](memreadstatcondbymulti-freezegroupnodesc-batch.md)（**编通待手测** · 子集）  
D326 Mem-X 按址统计有条件+解冻有组无备注：[memexecstatcondbymulti-unfreezegroupnodesc-batch.md](memexecstatcondbymulti-unfreezegroupnodesc-batch.md)（**编通待手测** · 子集）  
D327 HW-W 按址统计无条件+导出冻且有组址：[hwwritestatuncondbymulti-exportfrozengroupaddrs-batch.md](hwwritestatuncondbymulti-exportfrozengroupaddrs-batch.md)（**编通待手测** · 子集）  
D328 Mem-R 按址统计无条件+导出冻且无备注址：[memreadstatuncondbymulti-exportfrozennodescaddrs-batch.md](memreadstatuncondbymulti-exportfrozennodescaddrs-batch.md)（**编通待手测** · 子集）  
D329 Mem-X 按址统计无条件+导出未冻有备注址：[memexecstatuncondbymulti-exportunfrozendescaddrs-batch.md](memexecstatuncondbymulti-exportunfrozendescaddrs-batch.md)（**编通待手测** · 子集）  
D330 Soft 按址统计有条件址+复制冻且有组址：[softcountcondaddrbymulti-copyfrozengroupaddrs-batch.md](softcountcondaddrbymulti-copyfrozengroupaddrs-batch.md)（**编通待手测** · 子集）  
D331 HW 按址统计有条件址+复制冻且无备注址：[hwcountcondaddrbymulti-copyfrozennodescaddrs-batch.md](hwcountcondaddrbymulti-copyfrozennodescaddrs-batch.md)（**编通待手测** · 子集）  
D332 Mem 按址统计有条件址+复制未冻有备注址：[memcountcondaddrbymulti-copyunfrozendescaddrs-batch.md](memcountcondaddrbymulti-copyunfrozendescaddrs-batch.md)（**编通待手测** · 子集）  
D333 HW-W 按址复制有条件址+导出未冻无组址：[hwwritecopycondaddrbymulti-exportunfrozenungroupaddrs-batch.md](hwwritecopycondaddrbymulti-exportunfrozenungroupaddrs-batch.md)（**编通待手测** · 子集）  
D334 Mem-R 按址复制有条件址+导出冻且无组址：[memreadcopycondaddrbymulti-exportfrozenungroupaddrs-batch.md](memreadcopycondaddrbymulti-exportfrozenungroupaddrs-batch.md)（**编通待手测** · 子集）  
D335 Mem-X 按址复制有条件址+复制未冻无组址：[memexeccopycondaddrbymulti-copyunfrozenungroupaddrs-batch.md](memexeccopycondaddrbymulti-copyunfrozenungroupaddrs-batch.md)（**编通待手测** · 子集）  
D336 Soft 按址导出有条件行对+复制冻且有组行：[softexportcondaddrpairbymulti-copyfrozengrouprows-batch.md](softexportcondaddrpairbymulti-copyfrozengrouprows-batch.md)（**编通待手测** · 子集）  
D337 HW 按址导出有条件行对+复制冻且无备注行：[hwexportcondaddrpairbymulti-copyfrozennodescrows-batch.md](hwexportcondaddrpairbymulti-copyfrozennodescrows-batch.md)（**编通待手测** · 子集）  
D338 Mem 按址导出有条件行对+复制未冻有备注行：[memexportcondaddrpairbymulti-copyunfrozendescrows-batch.md](memexportcondaddrpairbymulti-copyunfrozendescrows-batch.md)（**编通待手测** · 子集）  
D339 Soft 按址复制有条件行对+导出未冻无组行：[softcopycondaddrpairbymulti-exportunfrozenungrouprows-batch.md](softcopycondaddrpairbymulti-exportunfrozenungrouprows-batch.md)（**编通待手测** · 子集）  
D340 HW 按址复制有条件行对+仅无备注有指针：[hwcopycondaddrpairbymulti-nodescptronly-batch.md](hwcopycondaddrpairbymulti-nodescptronly-batch.md)（**编通待手测** · 子集）  
D341 Mem 按址复制有条件行对+仅有备注无指针：[memcopycondaddrpairbymulti-descnoptronly-batch.md](memcopycondaddrpairbymulti-descnoptronly-batch.md)（**编通待手测** · 子集）  

D342 HW-W 按址复制有条件行对+导出冻且有指针址：[hwwritecopycondpairbymulti-exportfrozenptraddrs-batch.md](hwwritecopycondpairbymulti-exportfrozenptraddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D343 Mem-R 按址复制有条件行对+导出未冻有指针址：[memreadcopycondpairbymulti-exportunfrozenptraddrs-batch.md](memreadcopycondpairbymulti-exportunfrozenptraddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D344 Mem-X 按址复制有条件行对+复制冻且无指针址：[memexeccopycondpairbymulti-copyfrozennoptraddrs-batch.md](memexeccopycondpairbymulti-copyfrozennoptraddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D345 HW-W 按址导出有条件行对+复制未冻无指针址：[hwwriteexportcondpairbymulti-copyunfrozennoptraddrs-batch.md](hwwriteexportcondpairbymulti-copyunfrozennoptraddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D346 Mem-R 按址导出有条件行对+冻全部有组：[memreadexportcondpairbymulti-freezefrozengroup-batch.md](memreadexportcondpairbymulti-freezefrozengroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D347 Mem-X 按址导出有条件行对+解冻全部有组：[memexecexportcondpairbymulti-unfreezefrozengroup-batch.md](memexecexportcondpairbymulti-unfreezefrozengroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D348 Soft 按址导出无条件行对+冻全部有备注：[softexportuncondpairbymulti-freezefrozendesc-batch.md](softexportuncondpairbymulti-freezefrozendesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D349 HW 按址导出无条件行对+解冻全部有备注：[hwexportuncondpairbymulti-unfreezefrozendesc-batch.md](hwexportuncondpairbymulti-unfreezefrozendesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D350 Mem 按址导出无条件行对+冻全部无组：[memexportuncondpairbymulti-freezeungroupall-batch.md](memexportuncondpairbymulti-freezeungroupall-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D351 Soft 按址复制无条件行对+解冻全部无组：[softcopyuncondpairbymulti-unfreezeungroupall-batch.md](softcopyuncondpairbymulti-unfreezeungroupall-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D352 HW 按址复制无条件行对+导出冻且有指针行：[hwcopyuncondpairbymulti-exportfrozenptrrows-batch.md](hwcopyuncondpairbymulti-exportfrozenptrrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D353 Mem 按址复制无条件行对+导出未冻有指针行：[memcopyuncondpairbymulti-exportunfrozenptrrows-batch.md](memcopyuncondpairbymulti-exportunfrozenptrrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D354 HW-W 按址统计有条件址+复制冻且有指针行：[hwwritestatcondaddrbymulti-copyfrozenptrrows-batch.md](hwwritestatcondaddrbymulti-copyfrozenptrrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D355 Mem-R 按址统计有条件址+复制未冻有指针行：[memreadstatcondaddrbymulti-copyunfrozenptrrows-batch.md](memreadstatcondaddrbymulti-copyunfrozenptrrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D356 Mem-X 按址统计有条件址+导出冻且无指针行：[memexecstatcondaddrbymulti-exportfrozennoptrrows-batch.md](memexecstatcondaddrbymulti-exportfrozennoptrrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D357 Soft 按址统计有条件址+导出未冻无指针行：[softstatcondaddrbymulti-exportunfrozennoptrrows-batch.md](softstatcondaddrbymulti-exportunfrozennoptrrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D358 HW 按址统计有条件址+全部统一备注：[hwstatcondaddrbymulti-setalldescnoted-batch.md](hwstatcondaddrbymulti-setalldescnoted-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D359 Mem 按址统计有条件址+清空全部备注：[memstatcondaddrbymulti-clearalldesc-batch.md](memstatcondaddrbymulti-clearalldesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D360 HW-W 按址导出无条件址+全部统一分组：[hwwriteexportuncondaddrbymulti-setallgroupg2-batch.md](hwwriteexportuncondaddrbymulti-setallgroupg2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D361 Mem-R 按址导出无条件址+清空全部分组：[memreadexportuncondaddrbymulti-clearallgroup-batch.md](memreadexportuncondaddrbymulti-clearallgroup-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D362 Mem-X 按址导出无条件址+反转全部冻结：[memexecexportuncondaddrbymulti-invertallfreeze-batch.md](memexecexportuncondaddrbymulti-invertallfreeze-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D363 Soft 按址复制无条件址+导出有组有备注行：[softcopyuncondaddrbymulti2-exportgroupdescrows-batch.md](softcopyuncondaddrbymulti2-exportgroupdescrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D364 HW 按址复制无条件址+导出无组无备注行：[hwcopyuncondaddrbymulti2-exportungroupnodescrows-batch.md](hwcopyuncondaddrbymulti2-exportungroupnodescrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D365 Mem 按址复制无条件址+复制有组无备注行：[memcopyuncondaddrbymulti2-copygroupnodescrows-batch.md](memcopyuncondaddrbymulti2-copygroupnodescrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D366 HW-W 按址复制无条件址+复制无组有备注行：[hwwritecopyuncondaddrbymulti-copyungroupdescrows-batch.md](hwwritecopyuncondaddrbymulti-copyungroupdescrows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D367 Mem-R 按址复制无条件址+仅有备注有指针：[memreadcopyuncondaddrbymulti-descptronly-batch.md](memreadcopyuncondaddrbymulti-descptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D368 Mem-X 按址复制无条件址+仅无备注无指针：[memexeccopyuncondaddrbymulti-nodescnoptronly-batch.md](memexeccopyuncondaddrbymulti-nodescnoptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D369 Soft 按址导出有条件行对+仅无组有指针：[softexportcondpairbymulti2-ungroupptronly-batch.md](softexportcondpairbymulti2-ungroupptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D370 HW 按址导出有条件行对+仅有组无指针：[hwexportcondpairbymulti2-groupnoptronly-batch.md](hwexportcondpairbymulti2-groupnoptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D371 Mem 按址导出有条件行对+仅冻且无组：[memexportcondpairbymulti2-frozenungrouponly-batch.md](memexportcondpairbymulti2-frozenungrouponly-batch.md)（**手测 OK · 非宿主全集** · 子集）  

D372 Soft 按址统计有条件行对+导出冻且有备注址：[softstatcondpairbymulti-exportfrozendescaddrs-batch.md](softstatcondpairbymulti-exportfrozendescaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D373 HW 按址统计有条件行对+导出未冻无备注址：[hwstatcondpairbymulti-exportunfrozennodescaddrs-batch.md](hwstatcondpairbymulti-exportunfrozennodescaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D374 Mem 按址统计有条件行对+复制冻且有备注址：[memstatcondpairbymulti-copyfrozendescaddrs-batch.md](memstatcondpairbymulti-copyfrozendescaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D375 Soft 按址统计无条件行对+复制未冻无备注址：[softstatuncondpairbymulti-copyunfrozennodescaddrs-batch.md](softstatuncondpairbymulti-copyunfrozennodescaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D376 HW 按址统计无条件行对+冻全部无备注：[hwstatuncondpairbymulti-freezeallnodesc-batch.md](hwstatuncondpairbymulti-freezeallnodesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D377 Mem 按址统计无条件行对+解冻全部无备注：[memstatuncondpairbymulti-unfreezeallnodesc-batch.md](memstatuncondpairbymulti-unfreezeallnodesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D378 HW-W 按址复制无条件行对+导出冻且有组行：[hwwritecopyuncondpairbymulti-exportfrozengrouprows-batch.md](hwwritecopyuncondpairbymulti-exportfrozengrouprows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D379 Mem-R 按址复制无条件行对+导出未冻有组行：[memreadcopyuncondpairbymulti-exportunfrozengrouprows-batch.md](memreadcopyuncondpairbymulti-exportunfrozengrouprows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D380 Mem-X 按址复制无条件行对+复制冻且无组行：[memexeccopyuncondpairbymulti-copyfrozenungrouprows-batch.md](memexeccopyuncondpairbymulti-copyfrozenungrouprows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D381 HW-W 按址导出无条件行对+复制未冻无组行：[hwwriteexportuncondpairbymulti-copyunfrozenungrouprows-batch.md](hwwriteexportuncondpairbymulti-copyunfrozenungrouprows-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D382 Mem-R 按址导出无条件行对+删除冻且有指针：[memreadexportuncondpairbymulti-rmfrozenptr-batch.md](memreadexportuncondpairbymulti-rmfrozenptr-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D383 Mem-X 按址导出无条件行对+删除未冻无指针：[memexecexportuncondpairbymulti-rmunfrozennoptr-batch.md](memexecexportuncondpairbymulti-rmunfrozennoptr-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D384 Soft 按址计数有条件行对+删除有组有备注：[softcountcondpairbymulti-rmgroupdesc-batch.md](softcountcondpairbymulti-rmgroupdesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D385 HW 按址计数有条件行对+删除无组无备注：[hwcountcondpairbymulti-rmungroupnodesc-batch.md](hwcountcondpairbymulti-rmungroupnodesc-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D386 Mem 按址计数有条件行对+有组统一备注：[memcountcondpairbymulti-setdescgrouped-batch.md](memcountcondpairbymulti-setdescgrouped-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D387 HW-W 按址统计无条件址+无组统一备注：[hwwritestatuncondaddrbymulti-setdescungrouped-batch.md](hwwritestatuncondaddrbymulti-setdescungrouped-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D388 Mem-R 按址统计无条件址+有备注统一分组：[memreadstatuncondaddrbymulti-setgroupdescribed-batch.md](memreadstatuncondaddrbymulti-setgroupdescribed-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D389 Mem-X 按址统计无条件址+无备注统一分组：[memexecstatuncondaddrbymulti-setgroupundescribed-batch.md](memexecstatuncondaddrbymulti-setgroupundescribed-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D390 Soft 按址复制有条件行对+导出冻且有指针址：[softcopycondpairbymulti2-exportfrozenptraddrs2-batch.md](softcopycondpairbymulti2-exportfrozenptraddrs2-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D391 HW 按址复制有条件行对+导出未冻无指针址：[hwcopycondpairbymulti2-exportunfrozennoptraddrs-batch.md](hwcopycondpairbymulti2-exportunfrozennoptraddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D392 Mem 按址复制有条件行对+复制冻且无组址：[memcopycondpairbymulti2-copyfrozenungroupaddrs-batch.md](memcopycondpairbymulti2-copyfrozenungroupaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D393 HW-W 按址统计有条件行对+复制未冻有组址：[hwwritestatcondpairbymulti-copyunfrozengroupaddrs-batch.md](hwwritestatcondpairbymulti-copyunfrozengroupaddrs-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D394 Mem-R 按址统计有条件行对+仅冻且有组：[memreadstatcondpairbymulti-frozengrouponly-batch.md](memreadstatcondpairbymulti-frozengrouponly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D395 Mem-X 按址统计有条件行对+仅未冻有组：[memexecstatcondpairbymulti-unfrozengrouponly-batch.md](memexecstatcondpairbymulti-unfrozengrouponly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D396 Soft 按址统计无条件址+仅冻且有备注：[softstatuncondaddrbymulti2-frozendesconly-batch.md](softstatuncondaddrbymulti2-frozendesconly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D397 HW 按址统计无条件址+仅未冻无备注：[hwstatuncondaddrbymulti2-unfrozennodesconly-batch.md](hwstatuncondaddrbymulti2-unfrozennodesconly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D398 Mem 按址统计无条件址+仅冻且有指针：[memstatuncondaddrbymulti2-frozenptronly-batch.md](memstatuncondaddrbymulti2-frozenptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D399 HW-W 按址复制有条件行对+仅未冻有指针：[hwwritecopycondpairbymulti2-unfrozenptronly-batch.md](hwwritecopycondpairbymulti2-unfrozenptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D400 Mem-R 按址复制有条件行对+仅冻且无指针：[memreadcopycondpairbymulti2-frozennoptronly-batch.md](memreadcopycondpairbymulti2-frozennoptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  
D401 Mem-X 按址复制有条件行对+仅未冻无指针：[memexeccopycondpairbymulti2-unfrozennoptronly-batch.md](memexeccopycondpairbymulti2-unfrozennoptronly-batch.md)（**手测 OK · 非宿主全集** · 子集）  

D-av360 360误报后置：[av-false-positive-360.md](av-false-positive-360.md)（**open · 低优先**）  
文档规则 SSOT：[doc-writing-rules.md](doc-writing-rules.md)  

引擎拷贝：[engine-vendor-copy.md](engine-vendor-copy.md)（D42）  
协议草稿：[../NovusLab/protocols/backend-v0.md](../NovusLab/protocols/backend-v0.md)

## 出处规则（D34）

对 **ledger 新行**、**磨合待拍板选项**、**开搞切片及子项**，每条必须能填：

| 字段 | 含义 | 缺了会怎样 |
|------|------|------------|
| **父** | 父决策/切片 ID；顶层写 `—` | 子细则被当成平级「新功能」 |
| **取自** | 文档路径 / **宿主结构或符号** / 用户确认句 | 只能靠聊天记忆，换人即丢 |
| **依据** | 为何这样裁（一句可验收）；可含「相对宿主逻辑差在哪」 | 无法评测、无法回写 |
| **新能力？** | `否`=加厚/子细则 · `是`=须单独磨合，禁止夹带 | 范围膨胀、假完整 |

**强制**

1. 待拍板若给选项：★推荐项也必须带齐四字段（可缩写在选项正文里）。  
2. **禁止**无父、无取自的★推荐。  
3. 子节点 **不得**写成与父平级的新能力而不声明「新能力？=否」。  
4. 旧 D1–D32：**不**要求本轮一次性补全；**自 D33/D34 起新行强制**；改到某旧行时顺手补。  
5. 与 D30 叠加：落盘仍须 **现况 / 待办方向 / 回写旧文**。  
6. **宿主结构（D35）**：取自/依据若能对应 NovusDbg 或 ForgeLab，须写到 **可指回的结构**（目录/单元/API/分层），例如：  
   - NovusDbg：`src/dbg/debugger.cpp` · `TitanEngine.h` 的 `AttachDebugger`/`InitDebugW`/`StopDebug` · `bIsDebugging`/`WAITID_RUN`（见 G1）  
   - ForgeLab：`memscan.pas` 的 `TMemScan.firstscan`/`NextScan`/`TerminateScan` · `ProcessHandlerUnit` 的 `processid`/`processhandle` · `commontypedefs` 的 `soExactValue`/`vtDword`（见 G2）  
   禁止只写「取自 Novus/FL」。本刀若 **故意不调用** 宿主某层，取自须写明「对照 G1/G2 xxx；本刀用 yyy 代替」，避免假复用。  
7. **提及须标宿主（用户声明 · 叠 D35）**：磨合/聊天/切片里点到的**功能名**，须标明对齐来源是 **NovusDbg**、**ForgeLab**，或 **WC/NovusLab 自有**（非两边）；禁止裸写「断点/扫描/步过」让人分不清抄哪边。缩写可用 `【NovusDbg】` / `【ForgeLab】` / `【自有】`。  
8. **切片收口须写对照（用户声明 · 2026-12-13）**：凡标 `done` /「手测 OK」的开搞切片，正文须含 **对照表**（可短）：

| 列 | 填什么 |
|----|--------|
| **宿主** | `【NovusDbg】` / `【ForgeLab】` / `【自有】`（可并列） |
| **取块** | 可指回的模块/符号/账本 ID（叠 D35） |
| **关系** | **复刻子集** / **有意差异** / **优化**（三选一为主；可附一句） |
| **仍欠宿主** | 同名能力上还没对齐的部分（供召回与差异分析） |

禁止只写「done」而不说对照谁、取哪块、是子集还是改口。  
**全文 SSOT**：[doc-writing-rules.md](doc-writing-rules.md)（Cursor 规则：`.cursor/rules/novuslab-doc-rules.mdc`）。聊天同步的文档约定须落该文，禁止只留会话。

## 工作切片（父子与出处）

> 磨合确认号（35A/36A…）≠ 自动已写码；状态以本表与产物为准。

| ID | 期望（口语） | 父 | 取自 | 依据 | 新能力？ | 状态 |
|----|--------------|-----|------|------|----------|------|
| D33 / 35A | 同进程进程锚定；列表选进程；成功 Running；日志标明非 Titan | D23 · G1§2.4′ | **对照 Novus**：真调试附加入口是 `TitanEngine.AttachDebugger(pid,KillOnExit,DebugInfo,cb)`（`debugger.cpp` 调点）+ DebugLoop/`bIsDebugging`；**本刀不调用 Titan**，用 WinAPI `CreateToolhelp32Snapshot`/`Process32*` + `OpenProcess` + `QueryFullProcessImageNameW` 只交 pid/路径/arch（G1 锚定档）。产物：`ProcessAnchor` · `ProcessPickerDialog` · `DebugBackendClient::anchorProcess` | D28 传输未定，不能先拆外进程 DebugLoop；锚定≠调试，避免假 Paused | **否** | open · **码已编过**；待手测验收 |
| 36A | 打开文件=校验存在并记 path；**不**标 Running；提示 Init 未接 | **35A / D33** | **对照 Novus**：打开调试是 `InitDebugW(file,cmd,dir)`→新进程调试会话（G1 §2.1）；线框「打开文件调试」次要入口。**本刀不调用 InitDebugW**，只 `QFileInfo` + `setPendingDebugPath` | 无 Init 却标 Running/Paused = 假附加 | **否** | open · **同刀已编**；待手测 |
| D39 / 48A-1 | 调试出口语义：Attach `KillOnExit=false`；「脱离」vs「停止调试」；Init 主 Stop；关窗默认脱离 | **P-A5** · L-调试§5 · D17 | **对照 Novus**：`AttachDebugger(...,true,...)`（宿主 KillOnExit）；`cbDebugDetach`→`DetachDebuggerEx`；`cbDebugStop`→`StopDebug`（≥300ms 可 `TerminateProcess`）；Titan `DebugSetProcessKillOnExit`。**产品相对宿主改口** Attach 传 `false` | 同 pid 扫表+自用分析禁关窗误杀；两出口须可分 | **否** | open · **文档已落**；待真调试刀实现 |
| D40 / 49A | 同进程非 UI 工人线程 DebugLoop 过渡；协议形 API；D28 parked | **P-A6** · D21 · D28 · D39 · G3 | **对照**：G3 禁壳 UI 线程 DebugLoop；Titan `DebugLoop`/`AttachDebugger`；`backend-v0` 门面。**本刀不拍**传输介质 | 解锁 L-调试开码且不锁死外进程终态 | **否** | open · **文档已落**；待开码切片确认 |
| D41 / 50A+50B | 第一刀=态 `DebugRunning` + 真 attach + 首停 **Zydis 反汇+寄存器** + D39 出口；不含断点 UI/Init/扫 | **D40** · P-A1 · L-调试§4.1 · N-04/12/29 | **对照**：`SessionPhase`；`AttachDebugger`；Zydis；`GetContextDataEx`；G1 停住快照。相对纯 50A：本刀必须看得见反汇，不只日志条 | D37 禁「最小停住」冒充实齐；断点等仍可见 | **否** | open · **文档已落**；待开搞细则确认 |
| D42 / 51L4 | vendor 拷贝 Titan+zydis；不改 Novus 主树试验；bug 回馈原仓 | **D41** · D40 · 用户说明 | **取自**：NovusDbg `TitanEngine`/`zydis_wrapper`；用户「外指易伤原仓、适配量爆炸」 | 隔离改动面；接受双份短期漂移 | **否** | open · **文档已落**；开搞时执行拷贝 |
| D43 / 52A | 入口「进入调试」；continue 真接；step 骨架；可开搞 | **D41** · D42 · D39 | 契约真值表；`cbDebugRun*`；engine-vendor-copy | 补齐 UX/控制后再拷+写码 | **否** | open · **文档已落**；待开搞确认 |
| D44 / 53B | 只拷贝+编通；不接 UI | **D42** · D43 | engine-vendor-copy；NovusDbg `TitanEngine`/`zydis_wrapper` CMake | 降风险：先证明拷贝树可编，再动壳 | **否** | open · **编通已过**；壳未接；待下一刀 |
| D45 / 55C | 展开 L-扫描表文档；不开扫码 | **D38** · G2 · 账本 B | `TMemScan`/`ProcessHandler`/`addresslist`；line-L-debug 同构 | 文档并集；D41 接壳仍欠 | **否** | open · **文档已落** |
| D46 / 56A-1 | H1 自开读柄 + E1 C++ 对齐 FL 语义；不链 .pas | **D45** · P-B1 · P-B5 · D42 精神 | `ProcessHandlerUnit`；`TMemScan`；Pascal≠MSVC CMake | 仅锚定可扫；隔离 FL；与 Titan 柄分离 | **否** | open · **文档已落**；待开扫分刀 |
| D47 / 57A | 第一刀=精确值 dword + 工人线程 + 真 hits 换假桩 + cancel | **D46** · F-03 · G2 · backend-v0 | `firstscan(soExactValue,vtDword)`；D40 镜像过渡 | 阶段对齐；NextScan/表改冻仍可见 | **否** | open · **文档已落**；待开搞分刀 |
| D48 / 58A | 先扫核+编通/冒烟；不接 B UI | **D47** · D44 镜像 · D46 | E1 C++；H1 自开柄；G2 firstscan 语义 | 降风险：核可编再换桩 | **否** | open · **编通已过**（`novus_scan`/`nl_scan_smoke`）；壳未接 |
| D49 / 60A→61A | ScanWorkerClient 接 novus_scan；换假桩 | **D47** · D48 · D46 | ExactDwordScanner；[scan-stub-replace.md](scan-stub-replace.md) | 壳侧闭环第一刀 | **否** | done · **手测 OK**（能扫到） |
| D50 / 63A→64A | 调试接壳 | **D41** · D43 · D40 · D44 | [debug-shell-wire.md](debug-shell-wire.md)；AttachDebugger；Zydis | 壳侧调试第一刀 | **否** | done · **手测 OK**（进入→反汇→脱离/停止） |
| D51 / 66A | NextScan：上次 hits 上精确值 dword 再过滤 + cancel | **D47** · D49 · F-04 · G2 | FL `TMemScan.NextScan`（`memscan.pas` ≈751/8424）；对照 firstscan 已落地的 `ExactDwordScanner`；本刀**不**做 foundlist 文件态，内存持上次地址向量即可 | M0「结果→再过滤」；表改冻仍可见未做 | **否** | open · 范围已拍 |
| D51 / 68B | 开搞分刀：核+壳+smoke 同刀 | **D51/66A** | 用户「68B」；否决 ★67A | 尽快手测闭环 | **否** | open · **已拍** |
| D51 / 69A | Worker 持 uint64 hits；独立「再次扫描」；开始=first 清空；禁列表抠地址 | **68B** | D49 Worker；FL NextScan 输入=上次 found | 地址真理不在 QList 文案 | **否** | open · **已拍** |
| D51 / 70A | 脱离/reset/换 pid → clearHits；切 A/B 保留；调试进出本刀不清扫 hits | **69A** · D16 · H1 | next-scan-core §3；会话契约单一 pid | 防跨 pid 误 next | **否** | open · **已拍** |
| D51 / 71A | 执行序核→Worker→壳→MainWindow→smoke；手测 H1–H5 | **70A** | next-scan-core §8 | 同刀防半残 | **否** | done · **手测 OK**（再次扫描） |
| D52 / 73A | 磨地址表主题 | **D19** · D45 · F-05/06 | FL `addresslist.pas`；address-table-wire | M0 结果→表 | **否** | open · **已拍** |
| D52 / 74B | 第一刀=加入+改值+冻结同刀 | **73A** | `SetValue` / `ActivateSelected` / `ApplyFreeze` | 用户改口含冻；.CT 仍后 | **否** | open · **已拍** |
| D52 / 75A∪75B | 壳表模型/UX + novus_scan 写/冻；禁双真理 | **74B** | 用户「75A+75B」；D38 合成 | 冻循环非 UI 线程 | **否** | open · **已拍** |
| D52 / 76A | 先核 write/freeze+smoke 再接壳；同刀交付 | **75A∪75B** | D48 纪律；address-table-wire | 防半残 UI | **否** | done · **手测 OK** |
| D54 / ★A | 【NovusDbg】简单 SoftBP UI：双击下断+列表+删+命中闸；★X 拒抢 I3 | **D50** · D53 · M0 简单断点 · G1 | NovusDbg Titan `SetBPX`/`DeleteBPX`；对照用户断命中；【自有】`enterStopGate`；非 ForgeLab | M0 A 段「简单断点」；条件/HW/Init 仍可见 | **否** | done · **手测 OK** |
| D55 / ★A | 【NovusDbg】Init：exe 打开即 `InitDebugW`+DebugLoop+系统断首停 | **36A** · D39 · D50 · G1 | NovusDbg `InitDebugW`/`DebugLoop`/`UE_CH_SYSTEMBREAKPOINT`；非 ForgeLab | 打开文件从假记路径变真调试 | **否** | done · **手测 OK** |
| D55 / ★B | 【NovusDbg】Init 参数：命令行+工作目录对话框 → `InitDebugW` | **D55/★A** | NovusDbg `init` 参数面；非 ForgeLab | 无参程序不够测；表单半残风险已用极简两框 | **否** | done · **手测 OK** |
| D56 / ★A | 【NovusDbg】StepInto：闸上步入 + 工具栏钮；镜像 D53 | **D53** · G1 | NovusDbg Titan `StepInto`；【自有】`enterStopGate`；非 ForgeLab | 补齐继续/步过/步入 | **否** | done · **手测 OK** |
| D57 / ★C | 【NovusDbg】breakCondition：vendor ExpressionParser + Lab Titan 原子 + SoftBP 设条件 | **D54** · N-05/N-27 · G1 · D42 | NovusDbg `expressionparser`；`NlGetConditionValue`；非全量 `value.cpp`/符号；非 ForgeLab | 条件断点真接；符号/exprfunc 仍后 | **否** | done · **手测 OK** |
| D58 / ★A | 【NovusDbg】执行型 HW：`SetHardwareBreakPoint` EXECUTE+SIZE_1；列表 Soft/HW；槽满失败 | **D54** · N-27 · G1 | Titan `SetHardwareBreakPoint`/`DeleteHardwareBreakPoint`/`GetUnused…`；【自有】闸；非 ForgeLab | 断点族补 HW；写断/size 仍后 | **否** | done · **手测 OK** |
| D59 / ★A | 【NovusDbg】写 HW：WRITE+SIZE_1；列表 HW-W；手输地址 | **D58** · N-27 · G1 | Titan `UE_HARDWARE_WRITE`；共 DR 槽；非 ForgeLab | 盯内存写入；size/RW/memBP 仍后 | **否** | done · **手测 OK** |
| D60 / ★A | 【NovusDbg】内存写断：`SetMemoryBPXEx` WRITE + 基址/长度；列表 Mem-W | **D59** · N-27 · G1 | Titan memBP；RestoreOnHit；非 ForgeLab | 大范围写监视；READ/EXE mem 仍后 | **否** | done · **手测 OK** |

## 阶段对齐（D37 · 方法）

**参考已在**：NovusDbg（A）· ForgeLab（B）· 能力账本全集（D11）。  
**不是**「先做个最小能跑的再看丢了啥」——最小叙事会在阶段边界默删细节。  
**而是**「按阶段推进，每阶段对照参考的结构/逻辑做深；未进本阶段的项仍留在账本可见；多阶段后与参考对齐」。

| 说法 | 用 | 不用 |
|------|----|------|
| 阶段 N：调试对齐 Novus（附加会话→停住→反汇/寄存器→…按账本近/后排期） | ✓ | ✗「A 最小停住就算完」 |
| 阶段 M：扫描对齐 FL（精确值→再过滤→表→…） | ✓ | ✗「先糊一个假扫」当终态 |
| 本阶段交付 + **本阶段不做但入账** | ✓ | ✗ 不做就从文档消失 |

PE/W：有用，**不是**主链权重中心；可与阶段并行或后插（D23 改口）。

## 硬边界（摘要）

- 对接 = **账本对接 + 引擎复用（库/IPC）**；≠ HWND 嵌 Novus/ForgeLab。
- 假完整：只画线框却宣称 A+B 已结合；或只做 Novus 账本假装产品已齐；或「最小」做完假装对齐参考；或未刺探 FL/`TMemScan` 就默认自研扫描。
- 自用/离线分析与自用 mod、课堂自练；不做联机外挂投放叙事。

## 相关文档

- [capability-ledger-A-novus.md](capability-ledger-A-novus.md) — A 链（调试）
- [capability-ledger-B-forgelab.md](capability-ledger-B-forgelab.md) — B 链（扫描/表）**与 A 同轮、同级**
- [product-shell-wireframe.md](product-shell-wireframe.md) — 总线框（闸 2）
- [milestone-M0.md](milestone-M0.md) — 首里程完成定义
- [core-tech-doc-index.md](core-tech-doc-index.md) — ForgeLab/Novus **核心技术文档索引与缺口**（D26）
- [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md) — G3 复用/自研/禁止
- [novuslab-session-contract.md](novuslab-session-contract.md) — 会话真值表与坑账本（D36）
- [novuslab-capability-lines.md](novuslab-capability-lines.md) — 能力线与改后流程说明（D38）
- [INTEGRATION.md](INTEGRATION.md) — 共享核集成（既有）

## D542–D621
D542 Soft 按址统计无条件址Ⅵ + 冻全部有组：[softcountuncondaddr542-b542-batch.md](softcountuncondaddr542-b542-batch.md)（**手测 OK** · 子集）
D543 HW 按址统计无条件址Ⅵ + 解冻全部有组：[hwcountuncondaddr543-b543-batch.md](hwcountuncondaddr543-b543-batch.md)（**手测 OK** · 子集）
D544 Mem 按址统计无条件址Ⅵ + 冻全部无组：[memcountuncondaddr544-b544-batch.md](memcountuncondaddr544-b544-batch.md)（**手测 OK** · 子集）
D545 Soft 按址复制无条件址Ⅵ + 解冻全部无组：[softcopyuncondaddr545-b545-batch.md](softcopyuncondaddr545-b545-batch.md)（**手测 OK** · 子集）
D546 HW 按址复制无条件址Ⅵ + 冻全部有备注：[hwcopyuncondaddr546-b546-batch.md](hwcopyuncondaddr546-b546-batch.md)（**手测 OK** · 子集）
D547 Mem 按址复制无条件址Ⅵ + 解冻全部有备注：[memcopyuncondaddr547-b547-batch.md](memcopyuncondaddr547-b547-batch.md)（**手测 OK** · 子集）
D548 Soft 按址导出无条件址Ⅵ + 冻全部无备注：[softexportuncondaddr548-b548-batch.md](softexportuncondaddr548-b548-batch.md)（**手测 OK** · 子集）
D549 HW 按址导出无条件址Ⅵ + 解冻全部无备注：[hwexportuncondaddr549-b549-batch.md](hwexportuncondaddr549-b549-batch.md)（**手测 OK** · 子集）
D550 Mem 按址导出无条件址Ⅵ + 冻全部有指针：[memexportuncondaddr550-b550-batch.md](memexportuncondaddr550-b550-batch.md)（**手测 OK** · 子集）
D551 Soft 按址统计无条件行对Ⅵ + 解冻全部有指针：[softcountuncondpair551-b551-batch.md](softcountuncondpair551-b551-batch.md)（**手测 OK** · 子集）
D552 HW 按址统计无条件行对Ⅵ + 冻全部无指针：[hwcountuncondpair552-b552-batch.md](hwcountuncondpair552-b552-batch.md)（**手测 OK** · 子集）
D553 Mem 按址统计无条件行对Ⅵ + 解冻全部无指针：[memcountuncondpair553-b553-batch.md](memcountuncondpair553-b553-batch.md)（**手测 OK** · 子集）
D554 Soft 按址复制无条件行对Ⅵ + 清空全部备注：[softcopyuncondpair554-b554-batch.md](softcopyuncondpair554-b554-batch.md)（**手测 OK** · 子集）
D555 HW 按址复制无条件行对Ⅵ + 清空全部分组：[hwcopyuncondpair555-b555-batch.md](hwcopyuncondpair555-b555-batch.md)（**手测 OK** · 子集）
D556 Mem 按址复制无条件行对Ⅵ + 删除全部冻结：[memcopyuncondpair556-b556-batch.md](memcopyuncondpair556-b556-batch.md)（**手测 OK** · 子集）
D557 Soft 按址导出无条件行对Ⅵ + 删除全部未冻：[softexportuncondpair557-b557-batch.md](softexportuncondpair557-b557-batch.md)（**手测 OK** · 子集）
D558 HW 按址导出无条件行对Ⅵ + 删除全部无备注：[hwexportuncondpair558-b558-batch.md](hwexportuncondpair558-b558-batch.md)（**手测 OK** · 子集）
D559 Mem 按址导出无条件行对Ⅵ + 删除全部无组：[memexportuncondpair559-b559-batch.md](memexportuncondpair559-b559-batch.md)（**手测 OK** · 子集）
D560 Soft 按址统计有条件址Ⅵ + 删除全部指针：[softcountcondaddr560-b560-batch.md](softcountcondaddr560-b560-batch.md)（**手测 OK** · 子集）
D561 HW 按址统计有条件址Ⅵ + 删除全部非指针：[hwcountcondaddr561-b561-batch.md](hwcountcondaddr561-b561-batch.md)（**手测 OK** · 子集）
D562 Mem 按址统计有条件址Ⅵ + 全表统一备注 allnote：[memcountcondaddr562-b562-batch.md](memcountcondaddr562-b562-batch.md)（**手测 OK** · 子集）
D563 Soft 按址复制有条件址Ⅵ + 全表统一分组 allgrp：[softcopycondaddr563-b563-batch.md](softcopycondaddr563-b563-batch.md)（**手测 OK** · 子集）
D564 HW 按址复制有条件址Ⅵ + 清空全部指针基：[hwcopycondaddr564-b564-batch.md](hwcopycondaddr564-b564-batch.md)（**手测 OK** · 子集）
D565 Mem 按址复制有条件址Ⅵ + 全部标指针基：[memcopycondaddr565-b565-batch.md](memcopycondaddr565-b565-batch.md)（**手测 OK** · 子集）
D566 Soft 按址导出有条件址Ⅵ + 全部清指针基：[softexportcondaddr566-b566-batch.md](softexportcondaddr566-b566-batch.md)（**手测 OK** · 子集）
D567 HW 按址导出有条件址Ⅵ + 冻有组有备注：[hwexportcondaddr567-b567-batch.md](hwexportcondaddr567-b567-batch.md)（**手测 OK** · 子集）
D568 Mem 按址导出有条件址Ⅵ + 解冻有组有备注：[memexportcondaddr568-b568-batch.md](memexportcondaddr568-b568-batch.md)（**手测 OK** · 子集）
D569 Soft 按址统计有条件行对Ⅵ + 冻无组无备注：[softcountcondpair569-b569-batch.md](softcountcondpair569-b569-batch.md)（**手测 OK** · 子集）
D570 HW 按址统计有条件行对Ⅵ + 解冻无组无备注：[hwcountcondpair570-b570-batch.md](hwcountcondpair570-b570-batch.md)（**手测 OK** · 子集）
D571 Mem 按址统计有条件行对Ⅵ + 冻有指针有备注：[memcountcondpair571-b571-batch.md](memcountcondpair571-b571-batch.md)（**手测 OK** · 子集）
D572 Soft 按址复制有条件行对Ⅵ + 解冻有指针有备注：[softcopycondpair572-b572-batch.md](softcopycondpair572-b572-batch.md)（**手测 OK** · 子集）
D573 HW 按址复制有条件行对Ⅵ + 冻无指针无备注：[hwcopycondpair573-b573-batch.md](hwcopycondpair573-b573-batch.md)（**手测 OK** · 子集）
D574 Mem 按址复制有条件行对Ⅵ + 解冻无指针无备注：[memcopycondpair574-b574-batch.md](memcopycondpair574-b574-batch.md)（**手测 OK** · 子集）
D575 Soft 按址导出有条件行对Ⅵ + 冻有指针有组：[softexportcondpair575-b575-batch.md](softexportcondpair575-b575-batch.md)（**手测 OK** · 子集）
D576 HW 按址导出有条件行对Ⅵ + 解冻有指针有组：[hwexportcondpair576-b576-batch.md](hwexportcondpair576-b576-batch.md)（**手测 OK** · 子集）
D577 Mem 按址导出有条件行对Ⅵ + 冻无指针无组：[memexportcondpair577-b577-batch.md](memexportcondpair577-b577-batch.md)（**手测 OK** · 子集）
D578 HW-W 按址统计无条件址Ⅵ + 解冻无指针无组：[hwwritecountuncondaddr578-b578-batch.md](hwwritecountuncondaddr578-b578-batch.md)（**手测 OK** · 子集）
D579 Mem-R 按址统计无条件址Ⅵ + 有指针统一备注 pnote：[memreadcountuncondaddr579-b579-batch.md](memreadcountuncondaddr579-b579-batch.md)（**手测 OK** · 子集）
D580 Mem-X 按址统计无条件址Ⅵ + 无指针统一备注 npnote：[memexeccountuncondaddr580-b580-batch.md](memexeccountuncondaddr580-b580-batch.md)（**手测 OK** · 子集）
D581 HW-W 按址复制无条件址Ⅵ + 有指针统一分组 pgrp：[hwwritecopyuncondaddr581-b581-batch.md](hwwritecopyuncondaddr581-b581-batch.md)（**手测 OK** · 子集）
D582 Mem-R 按址复制无条件址Ⅵ + 无指针统一分组 npgrp：[memreadcopyuncondaddr582-b582-batch.md](memreadcopyuncondaddr582-b582-batch.md)（**手测 OK** · 子集）
D583 Mem-X 按址复制无条件址Ⅵ + 清空有指针备注：[memexeccopyuncondaddr583-b583-batch.md](memexeccopyuncondaddr583-b583-batch.md)（**手测 OK** · 子集）
D584 HW-W 按址导出无条件址Ⅵ + 清空无指针备注：[hwwriteexportuncondaddr584-b584-batch.md](hwwriteexportuncondaddr584-b584-batch.md)（**手测 OK** · 子集）
D585 Mem-R 按址导出无条件址Ⅵ + 清空有指针分组：[memreadexportuncondaddr585-b585-batch.md](memreadexportuncondaddr585-b585-batch.md)（**手测 OK** · 子集）
D586 Mem-X 按址导出无条件址Ⅵ + 清空无指针分组：[memexecexportuncondaddr586-b586-batch.md](memexecexportuncondaddr586-b586-batch.md)（**手测 OK** · 子集）
D587 HW-W 按址统计无条件行对Ⅵ + 删除冻且有指针：[hwwritecountuncondpair587-b587-batch.md](hwwritecountuncondpair587-b587-batch.md)（**手测 OK** · 子集）
D588 Mem-R 按址统计无条件行对Ⅵ + 删除未冻无指针：[memreadcountuncondpair588-b588-batch.md](memreadcountuncondpair588-b588-batch.md)（**手测 OK** · 子集）
D589 Mem-X 按址统计无条件行对Ⅵ + 导出冻行Ⅳ：[memexeccountuncondpair589-b589-batch.md](memexeccountuncondpair589-b589-batch.md)（**手测 OK** · 子集）
D590 HW-W 按址复制无条件行对Ⅵ + 复制未冻行Ⅳ：[hwwritecopyuncondpair590-b590-batch.md](hwwritecopyuncondpair590-b590-batch.md)（**手测 OK** · 子集）
D591 Mem-R 按址复制无条件行对Ⅵ + 导出有组行Ⅳ：[memreadcopyuncondpair591-b591-batch.md](memreadcopyuncondpair591-b591-batch.md)（**手测 OK** · 子集）
D592 Mem-X 按址复制无条件行对Ⅵ + 复制无组行Ⅳ：[memexeccopyuncondpair592-b592-batch.md](memexeccopyuncondpair592-b592-batch.md)（**手测 OK** · 子集）
D593 HW-W 按址导出无条件行对Ⅵ + 导出有备注行Ⅳ：[hwwriteexportuncondpair593-b593-batch.md](hwwriteexportuncondpair593-b593-batch.md)（**手测 OK** · 子集）
D594 Mem-R 按址导出无条件行对Ⅵ + 复制无备注行Ⅳ：[memreadexportuncondpair594-b594-batch.md](memreadexportuncondpair594-b594-batch.md)（**手测 OK** · 子集）
D595 Mem-X 按址导出无条件行对Ⅵ + 导出有指针行Ⅳ：[memexecexportuncondpair595-b595-batch.md](memexecexportuncondpair595-b595-batch.md)（**手测 OK** · 子集）
D596 HW-W 按址统计有条件址Ⅵ + 复制无指针行Ⅳ：[hwwritecountcondaddr596-b596-batch.md](hwwritecountcondaddr596-b596-batch.md)（**手测 OK** · 子集）
D597 Mem-R 按址统计有条件址Ⅵ + 导出冻且有组行Ⅳ：[memreadcountcondaddr597-b597-batch.md](memreadcountcondaddr597-b597-batch.md)（**手测 OK** · 子集）
D598 Mem-X 按址统计有条件址Ⅵ + 复制未冻无组行Ⅳ：[memexeccountcondaddr598-b598-batch.md](memexeccountcondaddr598-b598-batch.md)（**手测 OK** · 子集）
D599 HW-W 按址复制有条件址Ⅵ + 导出冻且有备注址Ⅳ：[hwwritecopycondaddr599-b599-batch.md](hwwritecopycondaddr599-b599-batch.md)（**手测 OK** · 子集）
D600 Mem-R 按址复制有条件址Ⅵ + 复制未冻无备注址Ⅳ：[memreadcopycondaddr600-b600-batch.md](memreadcopycondaddr600-b600-batch.md)（**手测 OK** · 子集）
D601 Mem-X 按址复制有条件址Ⅵ + 导出有指针有组址Ⅳ：[memexeccopycondaddr601-b601-batch.md](memexeccopycondaddr601-b601-batch.md)（**手测 OK** · 子集）
D602 HW-W 按址统计有条件行对Ⅵ + 复制无指针无组址Ⅳ：[hwwritecountcondpair602-b602-batch.md](hwwritecountcondpair602-b602-batch.md)（**手测 OK** · 子集）
D603 Mem-R 按址统计有条件行对Ⅵ + 仅冻Ⅳ：[memreadcountcondpair603-b603-batch.md](memreadcountcondpair603-b603-batch.md)（**手测 OK** · 子集）
D604 Mem-X 按址统计有条件行对Ⅵ + 仅未冻Ⅳ：[memexeccountcondpair604-b604-batch.md](memexeccountcondpair604-b604-batch.md)（**手测 OK** · 子集）
D605 HW-W 按址复制有条件行对Ⅵ + 仅有组Ⅳ：[hwwritecopycondpair605-b605-batch.md](hwwritecopycondpair605-b605-batch.md)（**手测 OK** · 子集）
D606 Mem-R 按址复制有条件行对Ⅵ + 仅无组Ⅳ：[memreadcopycondpair606-b606-batch.md](memreadcopycondpair606-b606-batch.md)（**手测 OK** · 子集）
D607 Mem-X 按址复制有条件行对Ⅵ + 仅有备注Ⅳ：[memexeccopycondpair607-b607-batch.md](memexeccopycondpair607-b607-batch.md)（**手测 OK** · 子集）
D608 HW-W 按址导出有条件行对Ⅵ + 仅无备注Ⅳ：[hwwriteexportcondpair608-b608-batch.md](hwwriteexportcondpair608-b608-batch.md)（**手测 OK** · 子集）
D609 Mem-R 按址导出有条件行对Ⅵ + 仅有指针Ⅳ：[memreadexportcondpair609-b609-batch.md](memreadexportcondpair609-b609-batch.md)（**手测 OK** · 子集）
D610 Mem-X 按址导出有条件行对Ⅵ + 仅无指针Ⅳ：[memexecexportcondpair610-b610-batch.md](memexecexportcondpair610-b610-batch.md)（**手测 OK** · 子集）
D611 Soft 按址统计行Ⅵ + 仅冻且有组Ⅳ：[softcountrow611-b611-batch.md](softcountrow611-b611-batch.md)（**手测 OK** · 子集）
D612 HW 按址统计行Ⅵ + 仅冻且有备注Ⅳ：[hwcountrow612-b612-batch.md](hwcountrow612-b612-batch.md)（**手测 OK** · 子集）
D613 Mem 按址统计行Ⅵ + 仅冻且无备注Ⅳ：[memcountrow613-b613-batch.md](memcountrow613-b613-batch.md)（**手测 OK** · 子集）
D614 Soft 按址复制行Ⅵ + 仅冻且无组Ⅳ：[softcopyrow614-b614-batch.md](softcopyrow614-b614-batch.md)（**手测 OK** · 子集）
D615 HW 按址复制行Ⅵ + 仅未冻无组Ⅳ：[hwcopyrow615-b615-batch.md](hwcopyrow615-b615-batch.md)（**手测 OK** · 子集）
D616 Mem 按址复制行Ⅵ + 仅未冻有组Ⅳ：[memcopyrow616-b616-batch.md](memcopyrow616-b616-batch.md)（**手测 OK** · 子集）
D617 Soft 按址导出行Ⅵ + 仅未冻有备注Ⅳ：[softexportrow617-b617-batch.md](softexportrow617-b617-batch.md)（**手测 OK** · 子集）
D618 HW 按址导出行Ⅵ + 仅未冻无备注Ⅳ：[hwexportrow618-b618-batch.md](hwexportrow618-b618-batch.md)（**手测 OK** · 子集）
D619 Mem 按址导出行Ⅵ + 仅有备注有组Ⅳ：[memexportrow619-b619-batch.md](memexportrow619-b619-batch.md)（**手测 OK** · 子集）
D620 Soft 按址复制址Ⅵ + 仅无备注有组Ⅳ：[softcopyaddr620-b620-batch.md](softcopyaddr620-b620-batch.md)（**手测 OK** · 子集）
D621 HW 按址复制址Ⅵ + 仅有备注无组Ⅳ：[hwcopyaddr621-b621-batch.md](hwcopyaddr621-b621-batch.md)（**手测 OK** · 子集）

## D622–D701
D622 Soft 按址复制行Ⅶ + 冻全部有组Ⅴ：[d622-copysoftbreakpointsbymulti-b-batch.md](d622-copysoftbreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D623 HW 按址复制行Ⅶ + 解冻全部有组Ⅴ：[d623-copyhwbreakpointsbymulti-b-batch.md](d623-copyhwbreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D624 Mem 按址复制行Ⅶ + 冻全部无组Ⅴ：[d624-copymembreakpointsbymulti-b-batch.md](d624-copymembreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D625 Soft 按址导出行Ⅶ + 解冻全部无组Ⅴ：[d625-exportsoftbreakpointsbymulti-b-batch.md](d625-exportsoftbreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D626 HW 按址导出行Ⅶ + 冻全部有备注Ⅴ：[d626-exporthwbreakpointsbymulti-b-batch.md](d626-exporthwbreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D627 Mem 按址导出行Ⅶ + 解冻全部有备注Ⅴ：[d627-exportmembreakpointsbymulti-b-batch.md](d627-exportmembreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D628 Soft 按址统计行Ⅶ + 冻全部无备注Ⅴ：[d628-countsoftbreakpointsbymulti-b-batch.md](d628-countsoftbreakpointsbymulti-b-batch.md)（**编通待手测** · 子集）
D629 HW-W 按址复制行Ⅶ + 解冻全部无备注Ⅴ：[d629-copyhwwritebreakpointsbymult-b-batch.md](d629-copyhwwritebreakpointsbymult-b-batch.md)（**编通待手测** · 子集）
D630 Mem-R 按址复制行Ⅶ + 冻全部有指针Ⅴ：[d630-copymemreadbreakpointsbymult-b-batch.md](d630-copymemreadbreakpointsbymult-b-batch.md)（**编通待手测** · 子集）
D631 Mem-X 按址复制行Ⅶ + 解冻全部有指针Ⅴ：[d631-copymemexecutebreakpointsbym-b-batch.md](d631-copymemexecutebreakpointsbym-b-batch.md)（**编通待手测** · 子集）
D632 Soft 按址复制址Ⅶ + 冻全部无指针Ⅴ：[d632-copysoftbreakpointaddressesb-b-batch.md](d632-copysoftbreakpointaddressesb-b-batch.md)（**编通待手测** · 子集）
D633 HW 按址复制址Ⅶ + 解冻全部无指针Ⅴ：[d633-copyhwbreakpointaddressesbym-b-batch.md](d633-copyhwbreakpointaddressesbym-b-batch.md)（**编通待手测** · 子集）
D634 Mem 按址复制址Ⅶ + 清空全部备注Ⅴ：[d634-copymembreakpointaddressesby-b-batch.md](d634-copymembreakpointaddressesby-b-batch.md)（**编通待手测** · 子集）
D635 Soft 按址导出址Ⅶ + 清空全部分组Ⅴ：[d635-exportsoftbreakpointaddresse-b-batch.md](d635-exportsoftbreakpointaddresse-b-batch.md)（**编通待手测** · 子集）
D636 HW 按址导出址Ⅶ + 删除全部冻结Ⅴ：[d636-exporthwbreakpointaddressesb-b-batch.md](d636-exporthwbreakpointaddressesb-b-batch.md)（**编通待手测** · 子集）
D637 Mem 按址导出址Ⅶ + 删除全部未冻Ⅴ：[d637-exportmembreakpointaddresses-b-batch.md](d637-exportmembreakpointaddresses-b-batch.md)（**编通待手测** · 子集）
D638 HW-W 按址导出行Ⅶ + 删除全部无备注Ⅴ：[d638-exporthwwritebreakpointsbymu-b-batch.md](d638-exporthwwritebreakpointsbymu-b-batch.md)（**编通待手测** · 子集）
D639 Mem-R 按址导出行Ⅶ + 删除全部无组Ⅴ：[d639-exportmemreadbreakpointsbymu-b-batch.md](d639-exportmemreadbreakpointsbymu-b-batch.md)（**编通待手测** · 子集）
D640 Mem-X 按址导出行Ⅶ + 删除全部指针Ⅴ：[d640-exportmemexecutebreakpointsb-b-batch.md](d640-exportmemexecutebreakpointsb-b-batch.md)（**编通待手测** · 子集）
D641 HW-W 按址统计行Ⅶ + 删除全部非指针Ⅴ：[d641-counthwwritebreakpointsbymul-b-batch.md](d641-counthwwritebreakpointsbymul-b-batch.md)（**编通待手测** · 子集）
D642 Mem-R 按址统计行Ⅶ + 全表备注 note5：[d642-countmemreadbreakpointsbymul-b-batch.md](d642-countmemreadbreakpointsbymul-b-batch.md)（**编通待手测** · 子集）
D643 Mem-X 按址统计行Ⅶ + 全表分组 grp5：[d643-countmemexecutebreakpointsby-b-batch.md](d643-countmemexecutebreakpointsby-b-batch.md)（**编通待手测** · 子集）
D644 HW-W 按址复制址Ⅶ + 清空指针基Ⅴ：[d644-copyhwwritebreakpointaddress-b-batch.md](d644-copyhwwritebreakpointaddress-b-batch.md)（**编通待手测** · 子集）
D645 Mem-R 按址复制址Ⅶ + 全部标指针基Ⅴ：[d645-copymemreadbreakpointaddress-b-batch.md](d645-copymemreadbreakpointaddress-b-batch.md)（**编通待手测** · 子集）
D646 Mem-X 按址复制址Ⅶ + 全部清指针基Ⅴ：[d646-copymemexecutebreakpointaddr-b-batch.md](d646-copymemexecutebreakpointaddr-b-batch.md)（**编通待手测** · 子集）
D647 Soft 按址复制有条件行Ⅶ + 冻有组无备注Ⅴ：[d647-copysoftconditionalbreakpoin-b-batch.md](d647-copysoftconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D648 HW 按址复制有条件行Ⅶ + 解冻有组无备注Ⅴ：[d648-copyhwconditionalbreakpoints-b-batch.md](d648-copyhwconditionalbreakpoints-b-batch.md)（**编通待手测** · 子集）
D649 Mem 按址复制有条件行Ⅶ + 冻无组有备注Ⅴ：[d649-copymemconditionalbreakpoint-b-batch.md](d649-copymemconditionalbreakpoint-b-batch.md)（**编通待手测** · 子集）
D650 Soft 按址导出有条件行Ⅶ + 解冻无组有备注Ⅴ：[d650-exportsoftconditionalbreakpo-b-batch.md](d650-exportsoftconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D651 HW 按址导出有条件行Ⅶ + 冻有指针无组Ⅴ：[d651-exporthwconditionalbreakpoin-b-batch.md](d651-exporthwconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D652 Mem 按址导出有条件行Ⅶ + 解冻有指针无组Ⅴ：[d652-exportmemconditionalbreakpoi-b-batch.md](d652-exportmemconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D653 HW-W 按址复制有条件行Ⅶ + 冻无指针有组Ⅴ：[d653-copyhwwriteconditionalbreakp-b-batch.md](d653-copyhwwriteconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D654 Mem-R 按址复制有条件行Ⅶ + 解冻无指针有组Ⅴ：[d654-copymemreadconditionalbreakp-b-batch.md](d654-copymemreadconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D655 Mem-X 按址复制有条件行Ⅶ + 冻有指针无备注Ⅴ：[d655-copymemexecuteconditionalbre-b-batch.md](d655-copymemexecuteconditionalbre-b-batch.md)（**编通待手测** · 子集）
D656 Soft 按址复制无条件行Ⅶ + 解冻有指针无备注Ⅴ：[d656-copysoftunconditionalbreakpo-b-batch.md](d656-copysoftunconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D657 HW 按址复制无条件行Ⅶ + 冻无指针有备注Ⅴ：[d657-copyhwunconditionalbreakpoin-b-batch.md](d657-copyhwunconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D658 Mem 按址复制无条件行Ⅶ + 解冻无指针有备注Ⅴ：[d658-copymemunconditionalbreakpoi-b-batch.md](d658-copymemunconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D659 Soft 按址导出无条件行Ⅶ + 冻行备注 f5：[d659-exportsoftunconditionalbreak-b-batch.md](d659-exportsoftunconditionalbreak-b-batch.md)（**编通待手测** · 子集）
D660 HW 按址导出无条件行Ⅶ + 未冻备注 uf5：[d660-exporthwunconditionalbreakpo-b-batch.md](d660-exporthwunconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D661 Mem 按址导出无条件行Ⅶ + 冻行分组 fg5：[d661-exportmemunconditionalbreakp-b-batch.md](d661-exportmemunconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D662 Soft 按址统计有条件行Ⅶ + 未冻分组 ufg5：[d662-countsoftconditionalbreakpoi-b-batch.md](d662-countsoftconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D663 HW 按址统计有条件行Ⅶ + 有组备注 g5：[d663-counthwconditionalbreakpoint-b-batch.md](d663-counthwconditionalbreakpoint-b-batch.md)（**编通待手测** · 子集）
D664 Mem 按址统计有条件行Ⅶ + 无组备注 ug5：[d664-countmemconditionalbreakpoin-b-batch.md](d664-countmemconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D665 Soft 按址统计无条件行Ⅶ + 有备注分组 d5：[d665-countsoftunconditionalbreakp-b-batch.md](d665-countsoftunconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D666 HW-W 按址导出有条件行Ⅶ + 无备注分组 nd5：[d666-exporthwwriteconditionalbrea-b-batch.md](d666-exporthwwriteconditionalbrea-b-batch.md)（**编通待手测** · 子集）
D667 Mem-R 按址导出有条件行Ⅶ + 删冻有备注Ⅴ：[d667-exportmemreadconditionalbrea-b-batch.md](d667-exportmemreadconditionalbrea-b-batch.md)（**编通待手测** · 子集）
D668 Mem-X 按址导出有条件行Ⅶ + 删未冻无备注Ⅴ：[d668-exportmemexecuteconditionalb-b-batch.md](d668-exportmemexecuteconditionalb-b-batch.md)（**编通待手测** · 子集）
D669 HW-W 按址复制无条件行Ⅶ + 删冻有组Ⅴ：[d669-copyhwwriteunconditionalbrea-b-batch.md](d669-copyhwwriteunconditionalbrea-b-batch.md)（**编通待手测** · 子集）
D670 Mem-R 按址复制无条件行Ⅶ + 删未冻无组Ⅴ：[d670-copymemreadunconditionalbrea-b-batch.md](d670-copymemreadunconditionalbrea-b-batch.md)（**编通待手测** · 子集）
D671 Mem-X 按址复制无条件行Ⅶ + 导出冻行Ⅴ：[d671-copymemexecuteunconditionalb-b-batch.md](d671-copymemexecuteunconditionalb-b-batch.md)（**编通待手测** · 子集）
D672 Soft 按址复制有条件址Ⅶ + 复制未冻行Ⅴ：[d672-copysoftconditionalbreakpoin-b-batch.md](d672-copysoftconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D673 HW 按址复制有条件址Ⅶ + 导出有组行Ⅴ：[d673-copyhwconditionalbreakpointa-b-batch.md](d673-copyhwconditionalbreakpointa-b-batch.md)（**编通待手测** · 子集）
D674 Mem 按址复制有条件址Ⅶ + 复制无组行Ⅴ：[d674-copymemconditionalbreakpoint-b-batch.md](d674-copymemconditionalbreakpoint-b-batch.md)（**编通待手测** · 子集）
D675 Soft 按址导出有条件址Ⅶ + 导出有备注行Ⅴ：[d675-exportsoftconditionalbreakpo-b-batch.md](d675-exportsoftconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D676 HW 按址导出有条件址Ⅶ + 复制无备注行Ⅴ：[d676-exporthwconditionalbreakpoin-b-batch.md](d676-exporthwconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D677 Mem 按址导出有条件址Ⅶ + 导出有指针行Ⅴ：[d677-exportmemconditionalbreakpoi-b-batch.md](d677-exportmemconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D678 Soft 按址复制无条件址Ⅶ + 复制无指针行Ⅴ：[d678-copysoftunconditionalbreakpo-b-batch.md](d678-copysoftunconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D679 HW 按址复制无条件址Ⅶ + 导出冻有组行Ⅴ：[d679-copyhwunconditionalbreakpoin-b-batch.md](d679-copyhwunconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D680 Mem 按址复制无条件址Ⅶ + 复制未冻无组行Ⅴ：[d680-copymemunconditionalbreakpoi-b-batch.md](d680-copymemunconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D681 Soft 按址导出无条件址Ⅶ + 导出冻有备注址Ⅴ：[d681-exportsoftunconditionalbreak-b-batch.md](d681-exportsoftunconditionalbreak-b-batch.md)（**编通待手测** · 子集）
D682 HW 按址导出无条件址Ⅶ + 复制未冻无备注址Ⅴ：[d682-exporthwunconditionalbreakpo-b-batch.md](d682-exporthwunconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D683 Mem 按址导出无条件址Ⅶ + 导出指针有组址Ⅴ：[d683-exportmemunconditionalbreakp-b-batch.md](d683-exportmemunconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D684 Soft 按址统计无条件址Ⅶ + 复制无指针无组址Ⅴ：[d684-countsoftunconditionalbreakp-b-batch.md](d684-countsoftunconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D685 HW 按址统计无条件址Ⅶ + 导出冻有指针行Ⅴ：[d685-counthwunconditionalbreakpoi-b-batch.md](d685-counthwunconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D686 Mem 按址统计无条件址Ⅶ + 复制未冻无指针行Ⅴ：[d686-countmemunconditionalbreakpo-b-batch.md](d686-countmemunconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D687 HW-W 按址统计有条件行Ⅶ + 仅冻Ⅴ：[d687-counthwwriteconditionalbreak-b-batch.md](d687-counthwwriteconditionalbreak-b-batch.md)（**编通待手测** · 子集）
D688 Mem-R 按址统计有条件行Ⅶ + 仅未冻Ⅴ：[d688-countmemreadconditionalbreak-b-batch.md](d688-countmemreadconditionalbreak-b-batch.md)（**编通待手测** · 子集）
D689 Mem-X 按址统计有条件行Ⅶ + 仅有组Ⅴ：[d689-countmemexecuteconditionalbr-b-batch.md](d689-countmemexecuteconditionalbr-b-batch.md)（**编通待手测** · 子集）
D690 HW-W 按址统计无条件行Ⅶ + 仅无组Ⅴ：[d690-counthwwriteunconditionalbre-b-batch.md](d690-counthwwriteunconditionalbre-b-batch.md)（**编通待手测** · 子集）
D691 Mem-R 按址统计无条件行Ⅶ + 仅有备注Ⅴ：[d691-countmemreadunconditionalbre-b-batch.md](d691-countmemreadunconditionalbre-b-batch.md)（**编通待手测** · 子集）
D692 Mem-X 按址统计无条件行Ⅶ + 仅无备注Ⅴ：[d692-countmemexecuteunconditional-b-batch.md](d692-countmemexecuteunconditional-b-batch.md)（**编通待手测** · 子集）
D693 Soft 按址统计有条件址Ⅶ + 仅有指针Ⅴ：[d693-countsoftconditionalbreakpoi-b-batch.md](d693-countsoftconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
D694 HW 按址统计有条件址Ⅶ + 仅无指针Ⅴ：[d694-counthwconditionalbreakpoint-b-batch.md](d694-counthwconditionalbreakpoint-b-batch.md)（**编通待手测** · 子集）
D695 Mem 按址统计有条件址Ⅶ + 仅冻且有组Ⅴ：[d695-countmemconditionalbreakpoin-b-batch.md](d695-countmemconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D696 HW-W 按址复制有条件址Ⅶ + 仅冻且有备注Ⅴ：[d696-copyhwwriteconditionalbreakp-b-batch.md](d696-copyhwwriteconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D697 Mem-R 按址复制有条件址Ⅶ + 仅冻且无备注Ⅴ：[d697-copymemreadconditionalbreakp-b-batch.md](d697-copymemreadconditionalbreakp-b-batch.md)（**编通待手测** · 子集）
D698 Mem-X 按址复制有条件址Ⅶ + 仅冻且无组Ⅴ：[d698-copymemexecuteconditionalbre-b-batch.md](d698-copymemexecuteconditionalbre-b-batch.md)（**编通待手测** · 子集）
D699 Soft 按址导出有条件行对Ⅶ + 仅未冻无组Ⅴ：[d699-exportsoftconditionalbreakpo-b-batch.md](d699-exportsoftconditionalbreakpo-b-batch.md)（**编通待手测** · 子集）
D700 HW 按址导出有条件行对Ⅶ + 仅未冻有组Ⅴ：[d700-exporthwconditionalbreakpoin-b-batch.md](d700-exporthwconditionalbreakpoin-b-batch.md)（**编通待手测** · 子集）
D701 Mem 按址导出有条件行对Ⅶ + 仅未冻有备注Ⅴ：[d701-exportmemconditionalbreakpoi-b-batch.md](d701-exportmemconditionalbreakpoi-b-batch.md)（**编通待手测** · 子集）
