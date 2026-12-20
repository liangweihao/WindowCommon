# 宿主对齐矩阵（活页 · 调试主）

> **SSOT 用途**：看「下一刀仍欠什么」。任务节奏仍在 [`../features/M-*.md`](../features/INDEX.md)；能力全集仍在 [capability-ledger-A-novus.md](capability-ledger-A-novus.md)。  
> **冲突时以本表「仍欠 / 排期」为准**；账本 A 长句只作历史，勿当队首。  
> **状态词**：`手测OK子集` / `已编·待手测` / `待你编译` / `未接` / `后` / `砍`  
> **扫表**：只一行「主路径可用」，不展开导出变体。  
> 校准：2026-12-22 · **路线 C 已降级**：调试 GUI 主场 = **扩展 NovusDbg 原树**；Lab 不再冲整壳一比一（见 [novusdbg-ux-1to1.md](novusdbg-ux-1to1.md)）

## 队首（按缺口默认）

| 排期 | ID | 下一刀整句 |
|------|-----|------------|
| **砍（换主场）** | G-CPU-VIRT / G-UX-CPU-PANE / 路线 C | 不在 Lab 仿宿主壳；调试 UX 改 NovusDbg 原树扩展 |
| 已编·待手测 | G-BP-EXCEPT | 异常过滤子集 + 入口/TLS（码已落） |
| 已编·待手测 | G-NAV-PANEL | 跟跳历史常驻三列（N-29 子集） |
| 已编·待手测 | G-NAV-TREE | 跟跳树·来处嵌套（N-29 子集） |
| 已编·待手测 | G-CALL-ARGS | 调用栈「参」旁注最多 4 字（N-13 子集） |
| 已编·待手测 | G-CALL-NAMED | 有 PDB 时「参」名=值（N-13 子集） |
| 已编·待手测 | G-CALL-TYPE | 有 PDB 时「参」名:类型=值（N-13 子集） |
| 已编·待手测 | G-CALL-GUI | 调用栈六列表格（N-13 子集） |
| 已编·待手测 | G-CALL-THEME | 调用栈弹窗/侧栏主题·Ctrl滚轮·人话列 |
| 已编·待手测 | G-UX-SIDE-RAIL | 调试页左右竖条二级面（IdeSideRail） |
| 文档已落 | G-CORE-SVC | 皮·统一核·多客户端（skin-core-multiclient） |
| 文档已落·挂起 | G-EDGE-LLM | 端侧主场·压缩阶梯·场景动态装载（§6c） |
| 已编·待手测 | G-UX-SETTINGS-DLG | 设置独立弹窗·暗色提示·显示可调 |
| 已编·待手测 | G-UX-TITLE-SESSION | 会话摘要进系统窗口标题 |
| 待你编译 | G-PE-BROWSER | 检视 PE：基础信息+分类树+搜索 |
| 待你编译 | G-THR-MAIN | 线程行标 [主线程] |
| 待你编译 | G-THR-STEP | 步进跟视图线程·RIP/EIP 大写 |
| 待你编译 | G-UX-ZOOM-MEM | Ctrl滚轮/画布缩放记忆 |
| 待你编译 | G-REG-HEX | 寄存器/切线程址大写回归 |
| 待你编译 | G-REG-DBL | 双击 RIP/通用寄存器 → 反汇跟跳 |
| 待你编译 | G-REG-CTX | 寄存器右键子集 + coder_night 主题 |
| 待你编译 | G-MOD-UNION | 模块列表 Enum∪LDR（补 WebView 等漏 dll） |
| 已编·待手测 | G-CALL-COLS | 按线程横排分列（N-13 子集） |
| 已编·待手测 | G-CALL-FOLLOWARG | 调用栈双击参列 /「跟参」Dump（N-13 子集） |
| 已编·待手测 | G-CALL-ARGN | 参1～参4 按序号跟参（N-13 子集） |
| 已编·待手测 | G-CALL-MANY | 旁观最多 4 列（N-13 子集） |
| 已编·待手测 | G-CALL-PEEKN | 旁观动态列最多 8（N-13 子集；已加厚 INF） |
| 已编·待手测 | G-CALL-INF | 旁观列不封顶·新 TID 新开（N-13 子集） |
| 已编·待手测 | G-CALL-PARAM | 「看参」窗≤16 形参（N-13 子集） |
| 已编·待手测 | G-CALL-CLOSE | 旁列 × 单列收回（N-13 子集） |
| 已编·待手测 | G-CALL-MOVE | 旁列 ←/→ 重排（N-13 子集） |
| 已编·待手测 | G-CALL-STRUCT | 看参指针 UDT 一层字段（N-13 子集） |
| 已编·待手测 | G-CALL-NEST | 看参嵌套≤2 层（N-13 子集） |
| 已编·待手测 | G-CALL-ARRAY | 看参数组前≤8 元（N-13 子集） |
| 已编·待手测 | G-CALL-DRAG | 旁列标题拖拽换位（N-13 子集） |
| 已编·待手测 | G-CALL-VALUDT | 看参值传 UDT 按槽展开（N-13 子集） |
| 已编·待手测 | G-CALL-REGUDT | 寄存器内 UDT≤8 按位拆（N-13 子集） |
| 已编·待手测 | G-CALL-POP | 旁列弹出浮动快照窗（N-13 子集；已加厚 DOCK） |
| 已编·待手测 | G-CALL-DOCK | 旁列 QDockWidget 停泊 + 闸停同步（N-13 子集；已加厚 GEO） |
| 已编·待手测 | G-CALL-DOCK-GEO | 旁观 Dock 几何按 TID 持久化（N-13 子集；已加厚 AREA） |
| 已编·待手测 | G-CALL-DOCK-AREA | 旁观 Dock 停靠区按 TID 持久化（N-13 子集；已加厚 STATE） |
| 已编·待手测 | G-CALL-DOCK-STATE | 主窗 saveState/geometry + 旁观 restoreState（N-13 子集；已加厚 TAB） |
| 已编·待手测 | G-CALL-DOCK-TAB | 多旁观非浮动 Dock tabify（N-13 子集；已加厚 SPLIT） |
| 已编·待手测 | G-CALL-DOCK-SPLIT | dockState 优先不强制叠；异侧 solo（N-13 子集；已加厚 BTN） |
| 已编·待手测 | G-CALL-DOCK-BTN | 旁观 Dock 标题栏叠/拆/×（N-13 子集；已加厚 DRAG） |
| 已编·待手测 | G-CALL-DOCK-DRAG | AllowTabbedDocks + GroupedDragging（N-13 子集） |
| 已编·待手测 | G-CALL-VARARG | 具名≥4 看参 … + 多窥栈字（N-13 子集） |
| 已编·待手测 | G-CALL-THIS | 首无名指针形参标 this（N-13 子集） |
| 已编·待手测 | G-CALL-FLOAT | 顶帧 float/double←XMM + 十进制旁注（N-13 子集；已加厚 VECTORCALL） |
| 已编·待手测 | G-CALL-VECTORCALL | __vectorcall 分计 + XMM0–5（N-13 子集；已加厚 HVA） |
| 已编·待手测 | G-CALL-HVA | vectorcall 下 float/double[2-4] 连占 XMM（N-13 子集；已加厚 YMM） |
| 已编·待手测 | G-CALL-YMM | vectorcall 下 m256/float[8]←YMM（N-13 子集；已加厚 M512） |
| 已编·待手测 | G-CALL-M512 | vectorcall 下 m512←ZMM_H（N-13 子集；已加厚 ZMM16） |
| 已编·待手测 | G-CALL-ZMM16 | ZMM16–21 整颗 / m512 回落（N-13 子集；已加厚 KMASK） |
| 已编·待手测 | G-CALL-KMASK | 看参 mmask←k1–k7（N-13 子集） |
| 已编·待手测 | G-CALL-DOCK-HANDLE | 旁观 Dock ⠿ 拖把手（N-13 子集） |
| 已编·待手测 | G-SYM-PDB | 符号树优先 PDB，无则导出（N-21 子集） |
| 已编·待手测 | G-BP-XCEPT-TABLE | 自定义异常码表最多 8（N-27 子集） |
| 已编·待手测 | G-BP-CHANCE | 异常一次/二次机会分栏（N-27 子集） |
| 已编·待手测 | G-BP-XCEPT-NOTE | 自定义异常码备注（N-27 子集） |
| 已编·待手测 | G-BP-SAVE | 异常过滤+码表 QSettings 持久化（N-27 子集） |
| 待你编译 | G-CPU-FNANALYZE | 反汇右键「分析当前函数」→ 会话表 + 函/尾 |
| 待你编译 | G-CPU-FNENDMARK | 会话函数段末标「尾」（函尾=单指令） |
| 待你编译 | G-CPU-STEPCENTER | 步进不自动跟 CIP；显式回到 CIP / 跟跳才居中（推翻原居中刀） |
| 待你编译 | G-CPU-STEFROM | 步进停记来处；跟来处可回 |
| **下一刀** | G-XREF | 找引用·日志手测收口（异步+loading 已在本机 exe） |
| 近 | G-XREF-JUMP / G-XREF-HEX | 手测收口找引用双击标「◇」与址大写 |
| 后 | N-13 | 编码子集已收（含 KMASK）；**已编**，待壳面手测收口 |
| 已编·待手测 | G-CPU-DOCK | 反汇独立 QDockWidget + 闸停同步（N-29 子集；已加厚 SCROLL/MOD/CACHE/PAGE） |
| 已编·待手测 | G-CPU-DOCK-SCROLL | Dock 反汇顶/底滚续解（N-29 子集；已加厚 PAGE） |
| 已编·待手测 | G-CPU-DOCK-MOD | Dock 标题 CIP 模块短名（N-29 子集；已加厚 XMOD） |
| 已编·待手测 | G-CPU-DOCK-CACHE | Dock 续解 pin + 跟主（N-29 子集；已加厚 PAGE） |
| 已编·待手测 | G-CPU-DOCK-PAGE | Dock 脱钩续页只写 Dock（N-29 子集；已加厚 CIP） |
| 已编·待手测 | G-CPU-DOCK-CIP | 脱钩 Dock 刷 CIP ▶ + 滚 CIP（N-29 子集；已加厚 FOCUS） |
| 已编·待手测 | G-CPU-DOCK-FOCUS | 脱钩 Dock 独立 ◇（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD | Dock 跨模块跟跳 A→B 提示（N-29 子集；已加厚 XMOD-GO/LIST） |
| 已编·待手测 | G-CPU-XMOD-GO | 点跨模边跟跳目标（N-29 子集；已加厚 LIST） |
| 已编·待手测 | G-CPU-XMOD-LIST | Dock 底跨模边表双击跟跳（N-29 子集；已加厚 PROC） |
| 已编·待手测 | G-CPU-XMOD-PROC | 模块表抽样跨模边弹表（N-29 子集；已加厚 CANVAS） |
| 已编·待手测 | G-CPU-XMOD-CANVAS | 抽样跨模圆排布画布可点边（N-29 子集；已加厚 NODE） |
| 已编·待手测 | G-CPU-XMOD-NODE | 画布节点可拖边随动（N-29 子集；已加厚 SAVE） |
| 已编·待手测 | G-CPU-XMOD-SAVE | 画布节点坐标 QSettings 落盘（N-29 子集；已加厚 DEEP） |
| 已编·待手测 | G-CPU-XMOD-DEEP | 模块多点抽样跨模边（N-29 子集；已加厚 EXPORT） |
| 已编·待手测 | G-CPU-XMOD-EXPORT | 导出表前 8 入口再探针（N-29 子集；已加厚 PAGE） |
| 已编·待手测 | G-CPU-XMOD-PAGE | 映像 4K 页踏进探针（N-29 子集；已加厚 EXEC） |
| 已编·待手测 | G-CPU-XMOD-REOPEN | 再看上次全跨不重扫（N-29 子集；已加厚 BANK） |
| 已编·待手测 | G-CPU-XMOD-EXEC | 可执行区段密踏进（N-29 子集；已加厚 STRIDE） |
| 已编·待手测 | G-CPU-XMOD-STRIDE | EXEC 0x200 / 每模≤96（N-29 子集；已加厚 STRIDE2） |
| 已编·待手测 | G-CPU-XMOD-BANK | 历次全跨边库落盘（N-29 子集；已加厚 CLEAR） |
| 已编·待手测 | G-CPU-XMOD-IAT | IAT 槽指针合成跨模边（N-29 子集；已加厚 ENTRY） |
| 已编·待手测 | G-CPU-XMOD-CLEAR | 清库删边库（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-ENTRY | PE 入口 + TLS≤4 探针（N-29 子集；已加厚 CFG） |
| 已编·待手测 | G-CPU-XMOD-CFG | 同模跟跳边（N-29 / CFG 子集；已加厚 CFGN） |
| 已编·待手测 | G-CPU-XMOD-CFGN | 同模 CFG 边≤160（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODF | 弹窗按 CIP 本模筛边（N-29 子集；已加厚 FIND） |
| 已编·待手测 | G-CPU-XMOD-THR | 线程 CIP≤32 探针（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP16 | 导出前 16 探针（N-29 子集；已加厚 EXP32） |
| 已编·待手测 | G-CPU-XMOD-FIND | 弹窗搜边过滤（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DUMP | 可见边导出 txt（N-29 子集；已加厚 COPY） |
| 已编·待手测 | G-CPU-XMOD-MODN | 扫模≤24（N-29 子集；已加厚 MODN2） |
| 已编·待手测 | G-CPU-XMOD-EDGEN | 跨模边≤300（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANKN | 边库≤1000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPY | 可见边复制剪贴板（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORT | 弹窗按目标址排序（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANKRO | 再看/边库只读不回写（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CIP | 全跨先解当前 CIP（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-ONLYX | 弹窗仅跨模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-ONLYL | 弹窗仅同模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-IATN | IAT 每模≤48（N-29 子集；已加厚 IATN2） |
| 已编·待手测 | G-CPU-XMOD-HOT | CIP 邻域密探针（N-29 子集；已加厚 HOT2） |
| 已编·待手测 | G-CPU-XMOD-FOLLOW | 边目标再解一层≤40（N-29 子集；已加厚 L1N） |
| 已编·待手测 | G-CPU-XMOD-FROM | 弹窗按来源址排序（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STAT | 弹窗跨模/同模计数（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-FOCUS | Dock 焦点/钉址进 HOT（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DEPTH2 | FOLLOW 二层≤24（N-29 子集；已加厚 L2N/DEPTH3） |
| 已编·待手测 | G-CPU-XMOD-NODF | 筛后藏无边节点（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-TLSN | TLS 探针≤8（N-29 子集；已加厚 TLSN2） |
| 已编·待手测 | G-CPU-XMOD-CLRALL | 清库+清再看（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-NODEGO | 画布节点双击跟跳（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE2 | 页踏每模≤40（N-29 子集；已加厚 PAGE3） |
| 已编·待手测 | G-CPU-XMOD-BACK | FOLLOW 目标向前解 8（N-29 子集；已加厚 BACK2） |
| 已编·待手测 | G-CPU-XMOD-WIREC | 跨模蓝/同模绿（N-29 子集；已加厚 WIREK） |
| 已编·待手测 | G-CPU-XMOD-STATF | 筛后顶栏动态计数（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-FIT | 筛后 fitInView（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-THRN | 线程 CIP≤48（N-29 子集；已加厚 THRN2） |
| 已编·待手测 | G-CPU-XMOD-LISTC | 表行跨模蓝/同模绿（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-RESET | 画布圆排布复位（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN2 | 同模 CFG≤240（N-29 子集；已加厚 CFGN3） |
| 已编·待手测 | G-CPU-XMOD-HL | 选中行橙粗高亮线（N-29 子集；已加厚 SYNC） |
| 已编·待手测 | G-CPU-XMOD-SYNC | 单击线选中表行（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-ZOOM | 弹窗 +/− 缩放（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN2 | 跨模边≤400（N-29 子集；已加厚 EDGEN3） |
| 已编·待手测 | G-CPU-XMOD-CALLP | call 优先 follow（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-FALL | 落空 BB 起点 follow（N-29 / CFG 子集） |
| 已编·待手测 | G-CPU-XMOD-NODCLICK | 单击节点筛该模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK2 | 边库≤1500（N-29 子集；已加厚 BANK3） |
| 已编·待手测 | G-CPU-XMOD-FALLE | 落空作同模 CFG 边（N-29 / CFG 子集） |
| 已编·待手测 | G-CPU-XMOD-STRIDE2 | EXEC 0x100 / ≤128（N-29 子集；已加厚 STRIDE3） |
| 已编·待手测 | G-CPU-XMOD-DEPTH3 | FOLLOW 三层≤16（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-LIN | 连续指令同模线性边（N-29 / CFG 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN3 | 同模 CFG≤320（N-29 子集；已加厚 CFGN4） |
| 已编·待手测 | G-CPU-XMOD-EDGEN3 | 跨模边≤500（N-29 子集；已加厚 EDGEN4） |
| 已编·待手测 | G-CPU-XMOD-MODN2 | 扫模≤32（N-29 子集；已加厚 MODN3） |
| 已编·待手测 | G-CPU-XMOD-EXP32 | 导出前 32（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE3 | 页踏≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-IATN2 | IAT≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-TLSN2 | TLS≤16（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BACK2 | 前向解≤16（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SELCOPY | 复制优先选中边（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CLRS | 一键清筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-THRN2 | 线程 CIP≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-ENTER | 边表回车跟跳（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT2 | CIP 邻域±0x100..400（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK3 | 边库≤2000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-KIND | 边标跳/落/线/导（N-29 / CFG 子集；已加厚 KINDF） |
| 已编·待手测 | G-CPU-XMOD-STRIDE3 | EXEC 0x80 / ≤160（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N | FOLLOW 一层≤56（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-KINDF | 种类筛跳/落/线/导（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-FROMGO | 跟来源址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN4 | 同模 CFG≤400（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STATK | 跳/落/线/导计数（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SHIFTGO | Shift+回车跟源（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN4 | 跨模边≤600（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-WIREK | 线色按跳/落/线/导（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N | FOLLOW 二层≤36（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN3 | 扫模≤40（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N | FOLLOW 三层≤24（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-ZOOM% | 画布缩放百分比（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK4 | 边库≤2500（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BBCNT | 块起点计数（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT3 | CIP 邻域±0x80×8（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN5 | 同模 CFG≤480（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BBF | 块筛跳∪落（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN5 | 跨模边≤720（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE4 | 页踏≤80/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP40 | 导出探针≤40/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN4 | 扫模≤48（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DEG | 节点出度/入度（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N2 | FOLLOW 一层≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N2 | FOLLOW 二层≤48（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STRIDE4 | EXEC 0x40≤200/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N2 | FOLLOW 三层≤32（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK5 | 边库≤3000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BACK3 | 前向解≤24（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-IATN3 | IAT≤80/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-THRN3 | 线程 CIP≤80（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-TLSN3 | TLS≤24/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PRED | 汇合点计数（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HUI | 汇合边〔汇〕+橙（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HUIF | 汇筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN6 | 同模 CFG≤560（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN6 | 跨模边≤840（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN5 | 扫模≤56（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYBB | 复制可见块址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DOM1 | 主入边〔主〕+红（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DOMF | 主筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE5 | 页踏≤96/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP48 | 导出探针≤48/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK6 | 边库≤3500（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DOMGO | 跟主入边目标（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYDOM | 复制可见主址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DOMW | 〔主〕线加粗（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N3 | FOLLOW 二层≤56（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N3 | FOLLOW 三层≤40（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN7 | 同模 CFG≤640（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HUIGO | 跟汇合边目标（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORTDOM | 〔主〕置顶排序（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN7 | 跨模边≤960（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN6 | 扫模≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N3 | FOLLOW 一层≤72（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORTHUI | 〔汇〕置顶排序（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYHUI | 复制可见汇址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK7 | 边库≤4000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE6 | 页踏≤112/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP56 | 导出探针≤56/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MHUI | 主∪汇合筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-RETK | ret/jmp 〔停〕BB 终点（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STOPF | 停边筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN8 | 同模 CFG≤720（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN8 | 跨模边≤1120（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BACK4 | 前向解≤32（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT4 | CIP 邻域±0x40×10（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STOPGO | 跟停边目标（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYSTOP | 复制可见停址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORTSTOP | 〔停〕置顶排序（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN7 | 扫模≤72（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE7 | 页踏≤128/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK8 | 边库≤4500（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP64 | 导出探针≤64/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STOPW | 〔停〕边加粗（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BBST | 块∪停合筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN9 | 同模 CFG≤800（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN9 | 跨模边≤1280（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N4 | FOLLOW 二层≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N4 | FOLLOW 三层≤48（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-STRIDE5 | EXEC 0x20/≤240（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BBSIZE | 块起点均距提示（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DOMCH | 〔主〕链最长跳数（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N4 | FOLLOW 一层≤80（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK9 | 边库≤5000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN8 | 扫模≤80（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE8 | 页踏≤144/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CHAINGO | 沿〔主〕链跟到尽头（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYCH | 复制〔主〕链址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BACK5 | 前向解≤40（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT5 | CIP 邻域±0x20×12（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-IATN4 | 每模 IAT≤96（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-THRN4 | 线程 CIP≤96（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-TLSN4 | 每模 TLS≤32（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORTBB | 〔跳〕〔落〕置顶排序（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYBBST | 复制可见块∪停址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN10 | 同模 CFG≤900（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN10 | 跨模边≤1440（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP72 | 导出探针≤72/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK10 | 边库≤5500（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CHAINREV | 沿〔主〕链逆走到根（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PREDGO | 跟入边来源（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N5 | FOLLOW 二层≤72（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N5 | FOLLOW 三层≤56（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN9 | 扫模≤88（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE9 | 页踏≤160/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYREV | 复制〔主〕逆链址（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BBGO | 跟块起点（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N5 | FOLLOW 一层≤88（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK11 | 边库≤6000（N-29 子集；已加厚 BANK12） |
| 已编·待手测 | G-CPU-XMOD-BACK6 | 前向解≤48（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXECN | EXEC 每模≤280（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYPRED | 复制入边来源（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN11 | 同模 CFG≤1000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN11 | 跨模边≤1600（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP80 | 导出探针≤80（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT6 | CIP 邻域±0x10×16（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE10 | 页踏≤176/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CHAINHL | 主链边高亮（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN10 | 扫模≤96（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK12 | 边库≤6500（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N6 | FOLLOW 二层≤80（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PREDHL | 入边扇入高亮（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N6 | FOLLOW 三层≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE11 | 页踏≤192/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DEGGO | 跟入度最高目标（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N6 | FOLLOW 一层≤96（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN12 | 同模 CFG≤1120（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN12 | 跨模边≤1760（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP88 | 导出探针≤88（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT7 | CIP 邻域±0x10×20（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK13 | 边库≤7000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN11 | 扫模≤104（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DEGHL | 密点入边高亮（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYDEG | 复制入度 Top12（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N7 | FOLLOW 二层≤88（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BACK7 | 前向解≤56（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE12 | 页踏≤208/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXECN2 | EXEC 每模≤320（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORTDEG | 按入度密排（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N7 | FOLLOW 三层≤72（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN13 | 同模 CFG≤1240（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN13 | 跨模边≤1920（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP96 | 导出探针≤96（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT8 | CIP 邻域±0x10×24（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK14 | 边库≤7500（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-OUTGO | 跟出度最高来源（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-COPYOUT | 复制出度 Top12（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L1N7 | FOLLOW 一层≤104（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN12 | 扫模≤112（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE13 | 页踏≤224/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BACK8 | 前向解≤64（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-SORTOUT | 按出度散排（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-OUTHL | 散点出边高亮（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L2N8 | FOLLOW 二层≤96（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-CFGN14 | 同模 CFG≤1360（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EDGEN14 | 跨模边≤2080（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXP104 | 导出探针≤104（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-HOT9 | CIP 邻域±0x10×28（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-BANK15 | 边库≤8000（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-DEGF | 入度≥2 密筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-OUTF | 出度≥2 散筛（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-L3N8 | FOLLOW 三层≤80（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-PAGE14 | 页踏≤240/模（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-MODN13 | 扫模≤120（N-29 子集） |
| 已编·待手测 | G-CPU-XMOD-EXECN3 | EXEC 每模≤360（N-29 子集） |
| **近编码** | N-29 | 全映像穷举 / BB·支配 CFG |
| 后 | N-27 | 分组树 |
| 砍（队首） | G-UX-* / 导出路径螺旋 | 壳面人话墙；唤醒=宿主主路径缺口清空后 |

## N-01～N-35（调试主）

| N/F | 宿主能力 | Lab 现况（一句） | 仍欠宿主（一句） | 落点 | 排期 |
|-----|----------|------------------|------------------|------|------|
| N-01 | 附加/打开调试 | 手测OK子集 | 反调试透明等 | M-META / fb-meta-shell | 后 |
| N-02 | x32/x64 | 近（主 x64） | Wow64 双视图 | M-MOD | 后 |
| N-03 | 内置汇编 | 迷你写回子集 · 待统一手测 | 全指令集 / `{$}` | fb-cpu-virtual-disasm | 后 |
| N-04 | 快速反汇编 | **手测OK子集**（页 64+128、近边预加载、滚续解、CIP） | 完整跟跳栈 GUI | fb-cpu-virtual-disasm | 后 |
| N-05 | C-like 表达式 | 写串/mem.write 子集手测 OK | 全量插件表达式 | fb-bp-suite | 后 |
| N-06 | 日志 | 清/滤/复制 + 结论筛 · 子集 | 独立日志窗 | fb-log-conclusion-filter | 后 |
| N-07 | 笔记 | 常驻子集 | 跨会话持久化 | fb-notes | 后 |
| N-08 | Memory map | 过滤/双击 Dump/改保护子集 | 完整 Map GUI | fb-map-dump | 后 |
| N-09 | 模块与符号 | 模块表/导出表子集 · 空导出人话 OK | 网络符号 · 完整树 | fb-modules-ldr | 后 |
| N-10 | 源码 | Source L1 提示跟 CIP | 完整源码窗 | fb-source | 后 |
| N-11 | 线程 | 列表/挂起/优先级子集 | 完整挂起态列 | fb-thread-suspend-batch | 后 |
| N-12 | 寄存器 | 读改/FLAGS/黄底子集 | 完整段描述符浏览器 | fb-cpu-virtual-disasm | 后 |
| N-13 | 调用栈 | CallStack L1 + **参/看参/ZMM16/KMASK/HANDLE/Dock 族 待你编译** | 写 k / 完整 AVX-512 ABI | fb-callstack | 近 |
| N-14 | SEH | .pdata 常驻子集 | 完整 SEH 链 / x86 | fb-seh | 后 |
| N-15 | Handles/特权/TCP | 常驻子集 | 完整句柄浏览器 | fb-handles | 后 |
| G-HND-FILEIO | 文件读写监控 | CreateFile/Read/Write SoftBP 子集 · 默认不停闸 | 句柄↔路径表 / NtCreateFile | fb-handles | 待你编译 |
| G-HND-FILEIO-DOCK | 文件深监控窗 | 独立 Dock 表+入口缓冲预览 ≤96B | 出口 n / 句柄↔路径 / 网络收发 | fb-handles | 待你编译 |
| N-16 | Dump | 工作台跟寄存器子集 | 完整多类型编辑器 | fb-map-dump | 后 |
| N-17 | 栈视图 | 槽旁注/Dump 子集 | 完整参数解码 | fb-stack-sym-annotate | 后 |
| N-18 | 修补 | 会话补丁日志+回滚子集 | 多文件补丁 | fb-patch-rollback | 后 |
| N-19 | 模块字符串 | ASCII+UTF-16 子集 | 全进程扫串 | fb-modules-ldr | 后 |
| N-20 | 书签/标签/JSON | 会话子集 | 自动持久化用户库 | fb-bookmarks-labels | 后 |
| N-21 | PDB 符号 | sym.name/fromname + **树 PDB 待你编译** | 完整树 / 网络符号 | fb-source / M-SYM | 近 |
| N-22 | 脚本 | 未接 | Lua/Python 宿主 | — | 后 |
| N-23 | 插件 API | 未接（untauri 挂起） | 插件宿主 | M-META | 后 |
| N-24 | 反调试 | 后 | 透明附加 | — | 后 |
| N-25 | Scylla | 未接 | Import 重建 | — | 后 |
| N-26 | Analysis | L1 模块→会话表 | 落盘 analadv | fb-xref | 后 |
| N-27 | 条件断点与追踪 | Soft/HW/Mem/条件/启停 + 事件停手测OK + **异常/码表/备注/SAVE待你编译** | 分组树 | fb-bp-suite · M-BP | 近 |
| N-28 | Trace 采集 | 导出/复制子集 | 完整采集 | fb-trace-view | 后 |
| N-29 | CPU 主视图 | CIP/箭头 + 跟跳树 + **Dock/XMOD DEGF/OUTF/L3N8 待你编译** | 全映像穷举 / BB·支配 CFG | fb-cpu-virtual-disasm | 近 |
| N-30 | Graph | L1 函数块表手测通过 | 完整 CFG 交互 | fb-graph | 后 |
| N-31 | 主题/热键 | 未接 | 可定制 | — | 后 |
| N-32 | 助记符帮助 | 迷你帮助子集 | 完整手册 | fb-cpu-virtual-disasm | 后 |
| N-33 | Code folding | 未接 | 折叠 | — | 后 |
| N-34 | Favourites | 未接 | 外工具菜单 | — | 后 |
| N-35 | Trace 视图 | L1 停录列表手测通过 | 全量采集 UI | fb-trace-view | 后 |
| F-* | 扫表主路径 | 首扫/再次/地址表可用 | 导出路径螺旋不占对齐 | M-SCAN | 辅·不占队首 |

## 「未接能力」菜单：真缺口 vs 占位

菜单在 `DebugModePage`「未接能力」。**勿把占位当按缺口队首。**

| 类 | 例（tid） | 怎么对待 |
|----|-----------|----------|
| **真缺口（近）** | 日志断点手测收口；找引用双击标 | 矩阵下一刀 / 近 |
| **已接子集** | 异常过滤勾选；入口/TLS；符号树 PDB 子集 | G-BP-EXCEPT / G-SYM-PDB 已编·待手测 |
| **真缺口（后）** | `source-panel-stub` · 完整符号树 / 跟跳 GUI | 矩阵「后」；T0–T4 主路径后再开 |
| **占位勿排期** | `script-stub` · `plugin-stub` · `scylla-stub` · `folding-stub` · `theme-stub` · `hotkey-stub` · `yara-stub` · `lua-stub` · `py-stub` · `api-tl-stub` | 账本已标后/砍；人话墙可留灰项 |
| **已有子集却仍挂 stub** | 部分 `handles-stub` / `ldr-stub` / `bp-disable-stub` 等 | 壳菜单未收口；能力以 M/fb 手测为准，不按 stub 名重开 |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-19 | 初版：对齐活页；下一刀=异常过滤+入口/TLS；N-04/N-27 与手测对齐；UX/导出挂起 |
| 2026-12-21 | 本机 `NovusLab\build\Release\NovusLab.exe`（09:58）已跑；队首原「待你编译」批量改为 **已编·待手测**（≠手测OK）；MCP 冒烟：scan/table/cond/note/analyze/pseudo 绿 |
| 2026-12-21 | G-CPU-FNANALYZE / G-CPU-FNENDMARK 码已落 · **待你编译** |
| 2026-12-21 | G-CPU-STEPCENTER 码已落 · **待你编译** |
