# 能力总账 A · NovusDbg（调试链）

> 防丢 SSOT · D11/D12 · 入账全集 ≠ 首包实现  
> 来源锚：`NovusDbg/docs/introduction/Feature-set.md` · `docs/gui/views/*`  
> 引擎默认：复用（D9）；壳：自有 UI+会话；**不嵌窗**（D8）

状态枚举：`首里程` / `近` / `后` / `砍` / `未定`

| ID | 能力（口语） | 来源 | 壳暴露（线框锚） | 引擎 | 状态 | 丢失风险 |
|----|--------------|------|------------------|------|------|----------|
| N-01 | 调试 EXE/DLL（附加/打开） | Feature-set Basic | 共用脊柱 K1 | 复用 Novus/系统调试 API | 首里程 | 无附加则双链皆空 |
| N-02 | x32/x64 Windows 目标 | Feature-set | 附加对话框 | 复用 | 近 | 只做 x64 会丢半边课/靶 |
| N-03 | 内置汇编 | Feature-set | CPU/汇编面板 | 复用 XED/asmjit 类 | 近（**迷你写回子集 R-351～R-358 2026-12-15 编通待手测**；全指令集/`{$}` 仍后） | 只能看不能改指令 |
| N-04 | 快速反汇编 | Feature-set | CPU 反汇主视图 | 复用 Zydis 类 | 首里程（读）/ 近（D115/D117/D133/D160**子集手测 OK**；**FB-CPU** 列表+滚底/滚顶续解 **编通待手测**；侧栏箭头/跟跳栈仍后） | CPU 面无灵魂 |
| N-05 | C-like 表达式 | Feature-set | 命令/断点条件 | 复用 | 近（D92 写串 + D97★A mem.write***子集手测 OK**；全量插件仍后） | 条件断点变弱 |
| N-06 | 日志 | Feature-set / Log view | Log 面板 | 自有会话+复用 | 近（D95 导出 + D99★A 清/滤 + D134★B 复制**子集手测 OK**；独立窗仍后） | 难复盘「刚才发生了什么」 |
| N-07 | 笔记 | Feature-set / Notes | Notes 面板 | 自有 | 后 | 注释流丢失 |
| N-08 | Memory map | Feature-set | 内存映射视图 | 复用 | 近（D112★A 导出 + D127★A 复制**子集手测 OK**；常驻过滤/双击 Dump **2026-12-15 编通待手测**；完整 GUI 仍后） | 不知区域属性 |
| N-09 | 模块与符号 | Feature-set | 模块/符号视图 | 复用 | 近（D128★A 复制模块 + D136★A 复制导出表**子集手测 OK**；符号树过滤/复制/双击跳转 + LDR↔Enum 对照/缺失告警 **2026-12-15 编通待手测**；网络符号仍后） | PE/符号断层 |
| N-10 | 源码视图 | Feature-set / Source | Source | 复用 PDB | **FB-Source L1 手测通过**（提示+跟 CIP；完整浏览仍后） | 见 [fb-source.md](../features/fb-source.md) |
| N-11 | 线程视图 | Feature-set | Threads | 复用 | 近（D114★A 导出 + D129★A 复制**子集手测 OK**；切线程连刷 TEB/栈/调用栈 **2026-12-15 编通待手测**；批量/优先级仍后） | 多线程问题难查 |
| N-12 | 寄存器视图（上下文相关） | Feature-set | CPU 寄存器 | 复用 | 首里程（读）/ 近（D116★A 导出 + D126★A 复制**子集手测 OK**） | 停住却看不懂上下文 |
| N-13 | 调用栈 | Feature-set / CallStack | Call stack | 复用 | **FB-CallStack L1 手测通过**（帧表跟跳；**2026-12-15** 面板复制/导出+视图 TID StackWalk 编通待手测；完整 GUI 仍后） | 见 [fb-callstack.md](../features/fb-callstack.md) |
| N-14 | SEH 视图 | Feature-set | SEH | 复用 | 近（**.pdata 常驻子集 R-361～R-368 2026-12-15 编通待手测**；完整 SEH 链/x86 仍后） | 异常路径盲区 |
| N-15 | Handles / 特权 / TCP 枚举 | Feature-set | 系统句柄等 | 复用 | 近（句柄+特权+**TCP 本 PID 常驻 R-251～R-258 2026-12-15 编通待手测**；完整句柄表/IPv6 仍后） | 资源类问题难查 |
| N-16 | 多类型内存 Dump | Feature-set | Dump 视图 | 复用 | 近（D118★A 导出 + D130★A 复制**子集手测 OK**；常驻选中→工作台 **2026-12-15 编通待手测**；完整编辑器仍后） | 只能看反汇不能看数据 |
| N-17 | 动态栈视图 | Feature-set | Stack | 复用 | 近（D120★A 导出 + D131★A 复制**子集手测 OK**；参数解码仍后） | 栈参数难跟 |
| N-18 | 可执行修补 | Feature-set | Patch | 复用 | 后 | 与 B 链「改」重叠需对齐 |
| N-19 | 动态识别模块与字符串 | Feature-set | 引用/字符串 | 复用 | 后 | 定位变慢 |
| N-20 | 用户库（注释/标签/书签 JSON） | Feature-set | 标签/书签 | 自有存储+复用 | 后 | 会话知识留不住 |
| N-21 | PDB 基础符号 | Feature-set | 符号解析 | 复用 | 近（D94 `sym.name` + D98★A `sym.fromname`**子集手测 OK**；符号树仍后） | 有 PDB 也像裸地址 |
| N-22 | 可扩展脚本 | Feature-set | 脚本面板 | 后置（与 FL Lua 对齐再定） | 后 | 自动化弱 |
| N-23 | 插件 API | Feature-set | 插件宿主策略 | 未定 | 后 | 生态后话 |
| N-24 | 基础反调试 | Feature-set | 设置/透明 | 复用 | 后 | 部分目标附不上 |
| N-25 | Import 重建（Scylla） | Feature-set Advanced | 工具 | 复用/外链工具 | 后 | dump 修复弱 |
| N-26 | Analysis | Feature-set Advanced | 分析 | 复用 | 后（全量仍后置；Lab **L1 分析当前模块→会话表** · 2026-12-14） | 无落盘 analadv；有模块 .pdata 灌表 |
| N-27 | 条件断点与追踪 | Feature-set Advanced | BP/Trace | 复用 | 近（D225–D266★A 粘贴/清除/按址复制导出统计**子集手测 OK** + D267–D286★A**子集手测 OK** + D287–D311★A**子集手测 OK** + D312–D341★A**子集手测 OK** + D342–D371★A**子集手测 OK** + D372–D401★A**子集手测 OK** + D402–D431★A 行对Ⅲ/类型无条件行对统计**子集****子集手测 OK**；D66 Trace ≠ 完整追踪 + D432–D461★A 无条件址/行对Ⅱ+有条件址Ⅲ**子集**编通待手测；D462–D491★A 混角批设续**子集**编通待手测；D432–D541★**子集手测 OK**；D542–D621★子集手测OK；D622–D701★**子集**编通待手测；D702–D781★**子集**编通待手测；D782–D861★**子集手测 OK**；D862–D961★**子集手测 OK**；D962–D1161★**子集手测 OK**；D1162–D1361★**子集手测 OK**；D1362–D1661★**子集手测 OK**；D1662–D2161★**子集**编通待手测） | 复杂停条件做不了 |
| N-28 | 追踪中采集数据 | Feature-set Advanced | Trace | 复用 | 后（D85 导出 + D134★A 复制**子集手测 OK**；完整采集仍后） | 动态采集弱 |
| N-29 | CPU 主视图（高亮/侧栏箭头等） | GUI / CPU view | **CPU 模式** | 自有 UI + 复用引擎 | 首里程（子集）/ 近（GUI 细节） | 9C 野心锚点；细节分行勿默删 |
| N-30 | Control flow graph | GUI / Graph | Graph | 复用 | **FB-Graph L1 手测通过**（函数窗块表；导出/复制已对齐 CFG） | 见 [fb-graph.md](../features/fb-graph.md) |
| N-31 | 配色/快捷键可定制 | GUI features | 设置 | 自有 | 后 | 皮后补（D5） |
| N-32 | 助记符/寄存器帮助 | GUI features | 帮助浮层 | 自有/复用 | 后 | 学习成本高 |
| N-33 | Code folding | GUI features | 反汇 | 自有 UI | 后 | 长函数难读 |
| N-34 | Favourites / 外工具 | Menus | 工具菜单 | 自有 | 后 | 工作流断 |
| N-35 | Trace 视图 | views/Trace | Trace | 复用 | **FB-Trace-View L1 手测通过**（停录列表跟 CIP；全量采集仍后） | 见 [fb-trace-view.md](../features/fb-trace-view.md) |

## 共用核（已从 WC 可接 · 挂在 A 旁路）

| ID | 能力 | 来源 | 状态 |
|----|------|------|------|
| W-01 | 安全 PE 解析 | `wc_pe_*` | 首里程 |
| W-02 | Path 路径追踪面板 | `wc_path_*` | 近（D87★B Lab Trace + D95★B ticnd 薄自动灌**子集手测 OK**；≠ `.trace64`） |
| W-03 | API 时间线 CAP-A | `wc_api_*` | 近 |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-11 | 初版骨架：自 Feature-set + views；状态多为草案，排版轮可改「首里程」子集 |
