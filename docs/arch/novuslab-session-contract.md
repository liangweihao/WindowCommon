# NovusLab · 会话契约与已知坑（D36）

> 目的：实现前把 **状态真值、不变量、坑、下一刀前置** 写死，降低返工。  
> 方法约束：文档够细 → 实现清晰；**错在哪也要写明**。  
> 结构：现况 · 契约 · 坑账本 · 待办（D30）  
> 出处规则：[product-decision-ledger.md](product-decision-ledger.md)#出处规则d34（D34/D35）  
> 宿主对照：[core-tech-novus-debug.md](core-tech-novus-debug.md)（G1）· [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md)（G2）· [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md)（G3）  
> **加厚进度 / 踩坑 / 续作同步（2026-12-13）**：[novuslab-grind-progress-sync.md](novuslab-grind-progress-sync.md)（截点 D461；≠ 本文会话态契约的替代）

## 1. 现况

| 项 | 事实 |
|----|------|
| 壳会话 | `NovusLab/src/SessionState.*`：`Detached` / `Attaching` / `Running` / `Paused` / `Disconnected` |
| 锚定（D33） | `ProcessAnchor` + `ProcessPickerDialog` + `DebugBackendClient::anchorProcess`；成功进 **`Running`**，日志写明「非 Titan」 |
| 打开文件（36A） | `setPendingDebugPath`；**不**进 Running；对照 Novus `InitDebugW` 未调用 |
| 运行控制三键 | 仍禁用（未真调试） |
| 未做 | Titan `AttachDebugger` / `InitDebugW` / DebugLoop；外进程（D28）；`wc_pe` 接线；真扫 |
| 文档债（已修本轮） | 旧 G1§2.5 曾把壳 `Running`≈宿主 `bIsDebugging` → **错误**；以本文为准 |

## 2. 契约（实现必须遵守）

### 2.1 产品态真值表（逻辑名）

`SessionPhase` 以本表为准（D41 起含 `DebugRunning`）；**禁止**把「锚定」叫成「已在调试」。

| 逻辑态 | 枚举（D41） | 用户可见 | 允许的操作 | 禁止误解 |
|--------|-------------|----------|------------|----------|
| 未附加 | `Detached` | 未附加；可有「待调试文件」旁注 | 附加进程、选文件记路径 | 有 pending 路径 ≠ 已调试 |
| 附加中 | `Attaching` | 附加中（锚定查询） | 等待选进程/查询 | 不得跳过失败直接 Running |
| **已锚定** | `Running`（文案：**已附加**；≠ 已在调试） | 真 pid / 文件名 / arch | 切 A/B/W；锚定脱离；入口 **「进入调试」**（D43） | **≠** 可断下、≠ 可步进、≠ `bIsDebugging` |
| 待调试路径 | （挂在 Detached 上的 `pendingDebugPath_`） | 会话条旁注路径 | 可再锚定真进程（P-A4） | ≠ InitDebugW 已发生 |
| **调试运行** | **`DebugRunning`**（D41 新增） | 真调试在跑 | continue/step；脱离/停止 | **禁止**复用裸 `Running` |
| **调试暂停** | `Paused` | 停住 + **IP 反汇 + 寄存器**（D41 本刀须可见） | 看快照；**continue 真接**（D43）；step 可骨架；脱离/停止 | 锚定成功 **禁止** 进 Paused |
| 断开只读 | `Disconnected` | 最后一帧只读 + 可重附 | 重新附加 | 不得假装仍在调试 |

未接 Titan 前：`DebugRunning`/`Paused`（调试）灰/禁用；仅锚定可用 `Running`。

### 2.2 不变量

1. **单一目标 pid**：A/B/W 共享同一锚定 pid（F-01 / N-01）；禁止两套互不理。  
2. **锚定 ≠ 调试**：未调用 `AttachDebugger` / `InitDebugW` 前，不得点亮继续/暂停/步过，不得宣称能下断。  
3. **失败诚实**：查询失败 → `Detached` + 问题态；禁止假 pid。  
4. **脱离（D39）**：锚定脱离 → `Disconnected`（D17）或回空。调试中须分两出口——**脱离** = `DetachDebuggerEx`（目标留活）；**停止调试** = `StopDebug`（可杀）。Attach 传 **`KillOnExit=false`**（相对宿主 `true`）。关窗默认走脱离。Init 打开的进程主结束用 Stop。  
5. **不嵌窗 / 不 UI 线程 DebugLoop**（D8 / G3）。  
6. **传输未定（D28）** + **过渡（D40）**：允许同进程、**非 UI** 工人线程 DebugLoop 作过渡；**禁止**写成终态外进程架构；迁进程后壳协议形 API 尽量不动。

### 2.3 与 Novus 宿主结构对照（D35）

| Novus（真调试） | NovusLab 本阶段 |
|-----------------|-----------------|
| `AttachDebugger(pid, true, fdProcessInfo, cbAttachDebugger)`（`debugger.cpp`≈3300；宿主 `KillOnExit=true`） | 锚定阶段 **不调用**；真附加时产品传 **`false`**（D39） |
| `cbDebugDetach` → `DetachDebuggerEx`；`cbDebugStop` → `StopDebug`（可 `TerminateProcess`） | 产品两出口对齐（D39）；协议勿把 detach 单绑 Stop |
| 失败：`NtCurrentTeb()->LastStatusValue`；`STATUS_PORT_ALREADY_SET` →「已在被调试」；然后仍走 `DbClose` / `CB_STOPDEBUG` 等收尾（≈3300–3326） | 锚定失败只清会话；将来真附加须处理「已被调试」等错误文案 |
| `InitDebugW` → 创建并调试 | 36A 只记路径 |
| `bIsDebugging` / `WAITID_RUN` / DebugLoop 线程 | 未接；壳 `Running` **不是** 这些 |

### 2.4 阶段前置（写码前读完 · D23/D37）

> **按阶段对齐参考**，禁止「最小做完即收口」。未进本阶段的能力仍留在账本可见（D11）。

#### 阶段 A · 调试对齐 Novus（主链 · 锚定之后）

| 项 | 契约 |
|----|------|
| 参考 | G1 · Novus `AttachDebugger`/`InitDebugW`/`StopDebug` · DebugLoop/`bIsDebugging`/`WAITID_RUN` · Feature-set / 能力账本 A |
| 本阶段要对齐的结构 | 进入调试会话 → 停住/继续/步 → 停住快照（IP 反汇+寄存器）→ 断点；失败/脱离/已在调试/KillOnExit（P-A5/A9） |
| 必须先拍清 | **P-A1→D41（`DebugRunning`）**、**P-A5→D39**、**P-A6→D40**、P-A9（失败 teardown） |
| 开码第一刀（D41） | 锚定→工人 attach→首停：**A 区 IP 反汇(Zydis)+寄存器**；`detach`/`stop`；**不做**断点 UI / Init / 扫 |
| 阶段未做完不等于砍掉 | 条件断点/图/Trace 等仍入账；本阶段文档写「本阶段交付 / 本阶段加厚排期 / 仍可见」 |
| 成功（阶段进展） | 对照宿主：能停住并看见上下文；**不是**「只做一个断点就宣称调试做完」 |

#### 阶段 B · 扫描对齐 ForgeLab（主链 · 按能力线展开，非「与 A 双轨抢工」）

| 项 | 契约 |
|----|------|
| 参考 | G2 · `TMemScan`/`ProcessHandler` · 能力账本 B |
| 与 A 关系（D38） | **重合**（如附加/同一目标）→ 一条会话线；**差异**（扫/表 vs 调试停住）→ 各自产品线再合并进壳；冲突（反汇）→ 已拍主场=A |
| pid / 句柄 | 与会话同一 pid；权限见 P-B1 |
| 同样禁止 | 假扫当终态；默删 F-07 等；把「展开两边核心」误写成两队同时开工 |

#### W · wc_pe（可并行/后插 · 非权重中心）

| 项 | 契约 |
|----|------|
| API | `wc_pe.h`：`wc_pe_parse_file` / `wc_pe_parse_memory`（[INTEGRATION.md](INTEGRATION.md)） |
| 输入优先级 | ① 可读 path → file；② 拒权/空 → 问题态说明；③ memory 待有读内存能力后 |
| 坑 | P-A3、P-A8 |

## 3. 坑账本（已知 · 实现前必读）

| ID | 坑 | 证据 / 取自 | 现在会怎样 | 缓解（文档/以后码） |
|----|-----|-------------|------------|---------------------|
| **P-A1** | 壳 `Running` 被理解成「已在调试」 | 旧 G1§2.5；`SessionPhase::Running` | 误点亮运行控制或假完整 | **D41**：新增 `DebugRunning`；`Running` 仅锚定；文案「已锚定」；`Paused` 仅调试停住 |
| **P-A2** | 目标进程退出后壳仍显示已锚定 | 无进程存活监视 | 后续扫/PE 怪失败 | 待办：定时 `OpenProcess` 探测或等调试事件；现文档登记 |
| **P-A3** | 路径拒权仍可锚定成功 | `ProcessAnchor` 设计如此 | `wc_pe_parse_file` 失败像 bug | W 刀须显式「路径不可读」；问题栏可黄提示 |
| **P-A4** | `pendingDebugPath` 与锚定 pid 双意图 | 36A + 35A | 用户以为打开文件=已附加 | 锚定成功清 pending（现码如此）；Detached 时旁注须写「未 Init」 |
| **P-A5** | Novus `AttachDebugger(..., KillOnExit=true, ...)` | `debugger.cpp`≈3300；Titan `DebugSetProcessKillOnExit` | 跟宿主则关窗/崩后端易误杀目标 | **D39**：Attach 传 `false`；主「脱离」=`DetachDebuggerEx`；次「停止」=`StopDebug`；关窗默认脱离 |
| **P-A6** | 同进程 UI 线程跑 DebugLoop | G3 禁止；D21 要外进程 | 卡死 UI、难迁传 | **D40**：禁 UI 线程；允许同进程**工人线程**过渡；D28/外进程仍终态；文档禁止把过渡当终态图 |
| **P-A7** | arch 误判（WOW64 / IsWow64Process2） | `ProcessAnchor.cpp` | 链错 bitness 后端 | 文档登记；真附加前复核 arch |
| **P-A8** | PE 文件 vs 进程内存镜像 | `wc_pe_parse_file` vs `_memory` | 只锚 pid 无路径时 W 空白 | 输入优先级见 §2.4；空结果要有原因句 |
| **P-A9** | 附加失败宿主仍走收尾 | `DbClose`/`CB_STOPDEBUG` 在 Attach 失败后仍执行（≈3320+） | 自研后端若半初始化须同样收尾 | 真附加刀写「失败也要 teardown」 |
| **P-B1** | 扫与调试句柄权限不同 | G2 `processhandle` vs TitanOpenProcess；line-L-scan §5.1 | 能锚不能扫或能断不能扫 | **D46=H1**：扫 worker 自开读柄；会话只供 pid；与 Titan 分离 |

## 4. 待办方向

| 顺序 | 项 | 账本 |
|------|-----|------|
| 0 | 本文；D36 契约 | 40A |
| 1 | D23 改口 + D37 阶段对齐（非最小） | 42A |
| 2 | **磨阶段 A 文档**（对齐 Novus 全结构/坑/本阶段交付与仍可见项） | D23/D37 |
| 3 | P-A5 / 脱离语义 → **D39 已拍** | 48A-1 |
| 4 | P-A6 → **D40 过渡已拍**；D28 仍 parked | 49A |
| 5 | **D44**：先拷贝+编通（不接 UI）；再下一刀接壳 | D44 · D41–D43 |
| — | 手测不急；P-A2 / P-B1 细账 | 后 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 初版：真值表、不变量、Novus 对照、wc_pe/Titan 前置、坑 P-A1…P-A9 / P-B1 |
| 2026-12-12 | 42A/D37：主链阶段 A→B；W 后插；废除「最小停住」叙事 |
| 2026-12-12 | 48A-1/D39：Detach∥Stop；Attach KillOnExit=false；关窗默认脱离 |
| 2026-12-12 | 49A/D40：同进程非 UI 工人线程过渡；D28 parked |
| 2026-12-12 | 50A+50B/D41：`DebugRunning`；本刀须 Zydis IP+寄存器 |
| 2026-12-12 | D42 vendor 拷贝；D43 入口+continue |
