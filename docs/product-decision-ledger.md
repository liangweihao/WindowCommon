# 新产品 · 已拍板账本

> 产品入口：`WindowCommon/NovusLab/`（临时代号）  
> 方法：product-behavior-grind · 2026-12-11  
> 状态：`open` = 已拍板未验收 · `done` = 已落地可指产物 · `parked` = 显式挂起  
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
| D16 | B 扫描进行中切走 A：**扫描继续**；底栏任务态可见（15A） | open | 分层 |
| D17 | 断开后主区：**最后一帧只读** + 「重新附加」（16A） | open | 分层 |
| D18 | 未附加点 B：进 B **空布局** + 横幅先附加（17A） | open | 分层 |
| D19 | **M0=18B**：壳+附加+PE+A 子集 + **真扫描→结果→地址表** + 灰锚/断开；真扫进 M0 | open | 首里程 |
| D20 | 临时代号 **NovusLab**；目录建议 `WindowCommon/NovusLab/`（19A） | open | 命名 |
| D21 | M0 引擎：**A=外进程调试后端（P1）+ B=外进程扫描 worker（P3）**（20B） | open | 引擎 |
| D22 | 壳 UI = **Qt Widgets + MSVC**（21A；开搞确认） | open | 栈 |
| — | **并入注记（origin e12900c）**：远端曾用 D23–D28 写「核心复用 / nvheadless / 文档先于码 / F1–F5 / 选程 / F1 真附加」，与本机 D23–D49 **撞号**。映射：远端 D23→本 D9+D42；D24→D21+D40（先同进程过渡）；D25→D26–D32；D26→D37；D27–D28→**D33 已实现**（Titan 仍 D41）。细则：[m0-engine-prep.md](m0-engine-prep.md) | parked | merge 2026-12-12 |
| D23 | M0 真化顺序（**42A 改口**）：**锚定/真附加 → A 调试阶段（对齐 Novus）→ B 扫描阶段（对齐 ForgeLab）**；**wc_pe/W 可并行或后插**，权重≠主链 | open | 下一刀 · 非「最小」 |
| D24 | M0 文档回写：壳铬可标骨架已验；真链路仍空（24A） | open | 文档 |
| D25 | 外进程传输（原 Q22）：**parked · 待讨论**；须按稳定性+扩展性再拍 | parked | 传输 |
| D26 | ForgeLab / NovusDbg **核心技术思路文档不得漏**；须有索引可点 | open | 知识防丢 |
| D27 | 下一刀节奏：**先 G1+G2 短核心思路文，再真附加**（25A / 改口自 25C） | open | 节奏 · 短文已落；下一刀=真附加 |
| D28 | 传输讨论焦点：稳定性 **与** 扩展性同等（26C）；仍 parked 至专项磨合 | parked | 传输 |
| D29 | 三元约束：**文档保真** · **发现问题/创新** · **服务 NovusLab 新产品** — 不可只取一角 | open | 方法 |
| D30 | 文档卫生：凡推进必写清 **现况 / 待办方向**；改节奏或落地后 **回写旧文**，禁止过时当真相 | open | 文档 |
| D31 | G1+G2 短文按四块结构落笔（30A）：现况·核心思路·NovusLab 切开·待办方向 | done | 文档 · 2026-12-12 |
| D32 | 31B→32C→33A：G1/G2 **加厚** + **G3 全文**（复用/自研/禁止）；补齐后再另轮谈开搞 | done | 文档 · 2026-12-12 |
| D33 | D23 第一刀=**进程锚定**（35A）：同进程真 pid/路径/arch；成功=Running；非 Titan；运行控制仍禁用 | open | 见 [工作切片](#工作切片父子与出处) |
| D34 | Open/子节点 **出处强制**：父 · 取自 · 依据 · 是否新能力；无出处不得★推荐 | done | 37A · 2026-12-12 |
| D35 | 取自/依据若已知 **NovusDbg / ForgeLab** 结构或逻辑：须写清模块/符号/分层，并回写 G1/G2/G3 或切片表；禁止只写仓名 | done | 38A 附带 · 2026-12-12 |
| D36 | 会话契约 + 已知坑 SSOT：`novuslab-session-contract.md`；修正 Running≠调试；手测不急、文档先细 | done | 40A · 2026-12-12 |
| D37 | 节奏=**按阶段对齐参考**（Novus/FL 已在），**禁止「最小实现」叙事**；阶段可重，终态对齐账本全集；阶段未做项必须仍可见（叠 D11） | done | 42A + 用户改口 · 2026-12-12 |
| D38 | 多参考展开：**重合→一条产品线**；**差异→待合并新线**；**冲突→磨合谁优谁劣**。禁止理解成 A/B「双轨同时开工」。磨合产出须含 **流程说明（改后怎么走）** | done | 纠正 44B 误读 · 2026-12-12 |
| D39 | 调试出口（48A-1）：Attach **`KillOnExit=false`**（相对宿主 `true`：冲突选产品）；主钮「脱离」=`DetachDebuggerEx`（留活）；次「停止调试」=`StopDebug`（可杀）；Init 主结束=`Stop`；关窗默认脱离。消 P-A5 开码阻塞 | open | 48A-1 · 见切片 |
| D40 | 开码落点（49A）：允许 **同进程、非 UI 工人线程** DebugLoop 作**过渡**；壳仍走协议形客户端；`backend-v0` 已分 detach/stop；**D28 仍 parked**；过渡≠终态外进程（D21） | open | 49A · 见切片 · 消 P-A6 开码阻塞 |
| D41 | 开码第一刀（**50A+50B**）：态加 `DebugRunning`（`Running` 仅锚定；`Paused`=调试停住）；本刀须 **IP 反汇(Zydis)+寄存器** 可见于 A 区；工人 `attach`→首停→`detach`/`stop`；不做断点 UI / Init / 扫（仍可见） | open | 50A+50B · 见切片 |
| D42 | 引擎依赖（**51L4 / 用户改口**）：前期 **vendor 拷贝** TitanEngine + zydis_wrapper 进 WC；**不**外指改 NovusDbg 主树；隔离试验；发现的引擎 bug **优先最小补丁回馈**原仓 | open | 见 [engine-vendor-copy.md](engine-vendor-copy.md) |
| D43 | 开搞细则（52A）：已锚定后入口 **「进入调试」**；本刀 **continue 真接**；step 可骨架；然后按 D41+D42 开搞（先拷再写） | open | 52A · 见切片 |
| D44 | 开搞分刀（**53B**）：**先只 vendor 拷贝 + CMake 编通**；**不**接 UI / SessionPhase / DebugBackend Titan；冒烟目标可另立，禁止本刀改产品壳行为 | open | 53B · **编通已过** · engine-vendor-copy |
| D45 | 文档刀（**55C**）：展开 **L-扫描表** 正文 `line-L-scan.md`；**不**开扫码、**不**接调试壳；与 D41 接壳交错时禁双轨抢实现 | open | 55C · 见 line-L-scan |
| D46 | 扫句柄+引擎落点（**56A-1**）：**H1** 扫 worker 自开读柄（会话只供 pid，与 Titan 调试柄分离）；**E1** WC 内 **C++** 扫核语义对齐 `firstscan`/`NextScan`/`TerminateScan`，**不**把 ForgeLab `.pas` 链进 Qt；隔离 FL 主树 | open | 56A-1 · line-L-scan §5 |
| D47 | 开扫第一刀（**57A**）：精确值 **vtDword** + 同进程**工人线程** + 真 hits **替换假桩** + cancel（Terminate 语义）；**不做** NextScan / 地址表改冻 / 外进程（加厚/仍可见） | open | 57A · line-L-scan §4 |
| D48 | 开扫开搞分刀（**58A**）：**先只 C++ 扫核 + 编通/冒烟**（自开柄 H1、精确值 dword）；**不**接 `ScanModePage` / 换假桩；通过后再接 D47 壳侧 | open | 58A · **编通已过** · 镜像 D44 |
| D49 | 接假桩（**60A→61A**）：`ScanWorkerClient` 工人线程调 `novus_scan`；真 hits + cancel；会话 pid（H1）；**不做** NextScan/表改冻/调试接壳 | done | 61A · **手测 OK**（能扫到 · 2026-12-12）· [scan-stub-replace.md](scan-stub-replace.md) |
| D50 | 调试接壳（**63A→64A**）：`DebugRunning` + 进入调试 + 工人 Titan attach + 首停 Zydis/寄存器 + continue + D39 两出口；**不做**断点 UI/Init | done | 64A · **手测 OK**（进入→反汇→脱离/停止 · 2026-12-12）· [debug-shell-wire.md](debug-shell-wire.md) |
| D51 | 再过滤（**66A–71A**）：NextScan 细则已拍；核+壳+smoke 同刀；**码未写** | parked | **72B**：执行挂起 · [next-scan-core.md](next-scan-core.md) · 放行后再开搞 |
| D52 | 地址表（**73A–76A**）：加入+改值+冻结；壳 `AddressTableClient` + 核 `writeDword`/`DwordFreezeService`；smoke OK；**D51 parked**；待手测 | open | 76A · [address-table-wire.md](address-table-wire.md) · **码已接编过** |

闸 2 排版：[product-shell-wireframe.md](product-shell-wireframe.md)  
M0：[milestone-M0.md](milestone-M0.md)  
壳骨架：[`../NovusLab/`](../NovusLab/)（Qt+MSVC；后端仍为桩）  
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
NextScan 核刀：[next-scan-core.md](next-scan-core.md)（D51 · parked）  
地址表：[address-table-wire.md](address-table-wire.md)（D52）  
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
   - Novus：`src/dbg/debugger.cpp` · `TitanEngine.h` 的 `AttachDebugger`/`InitDebugW`/`StopDebug` · `bIsDebugging`/`WAITID_RUN`（见 G1）  
   - ForgeLab：`memscan.pas` 的 `TMemScan.firstscan`/`NextScan`/`TerminateScan` · `ProcessHandlerUnit` 的 `processid`/`processhandle` · `commontypedefs` 的 `soExactValue`/`vtDword`（见 G2）  
   禁止只写「取自 Novus/FL」。本刀若 **故意不调用** 宿主某层，取自须写明「对照 G1/G2 xxx；本刀用 yyy 代替」，避免假复用。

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
| D51 / 71A | 执行序核→Worker→壳→MainWindow→smoke；手测 H1–H5 | **70A** | next-scan-core §8 | 同刀防半残 | **否** | parked · 细则保留；**72B 挂起执行** |
| D52 / 73A | 磨地址表主题 | **D19** · D45 · F-05/06 | FL `addresslist.pas`；address-table-wire | M0 结果→表 | **否** | open · **已拍** |
| D52 / 74B | 第一刀=加入+改值+冻结同刀 | **73A** | `SetValue` / `ActivateSelected` / `ApplyFreeze` | 用户改口含冻；.CT 仍后 | **否** | open · **已拍** |
| D52 / 75A∪75B | 壳表模型/UX + novus_scan 写/冻；禁双真理 | **74B** | 用户「75A+75B」；D38 合成 | 冻循环非 UI 线程 | **否** | open · **已拍** |
| D52 / 76A | 先核 write/freeze+smoke 再接壳；同刀交付 | **75A∪75B** | D48 纪律；address-table-wire | 防半残 UI | **否** | open · **编通+smoke OK**；待手测 |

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
