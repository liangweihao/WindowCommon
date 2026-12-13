# L-调试 · 对齐 Novus（能力线展开 · 47A）

> **线**：差异线（主参考 NovusDbg）；与 L-扫描表并列挂在 **L-会话** 上（D38）。  
> **方法**：按阶段加厚对齐参考（D37），禁止「最小做完即收口」；须含 **流程说明**。  
> 父： [novuslab-capability-lines.md](novuslab-capability-lines.md) · G1 · 会话契约 · 能力账本 A  
> **现况**：D33 锚定已编；**D50/D53–D71 手测 OK（均为宿主子集，≠全集）**；D72 切线程+栈编通待手测；全量 exprfunc/完整 Trace/CFG/AA **仍可见**。文档规则：[doc-writing-rules.md](doc-writing-rules.md)。

## 1. 现况

| 项 | 事实 |
|----|------|
| NovusLab | `DebugModePage` + 进入调试；首停 Zydis 反汇+寄存器；continue；D39 双出口（见 [debug-shell-wire.md](debug-shell-wire.md)） |
| 会话 | D33 `Running`=锚定；`DebugRunning`；`Paused`=调试停住 |
| 宿主仓 | `E:\code\NovusDbg` · `src/dbg/`（对照）；产品链 **vendor** `third_party/novus_engine` |
| 协议 | `backend-v0` 形客户端；**D40** 同进程工人线程过渡；D28 parked |
| 已交（D50/D53/D54） | 真 attach + 首停反汇/寄存器 + continue + StepOver + SoftBP 下断/命中 + detach/stop |
| 仍可见未做 | 【NovusDbg】全量 exprfunc/插件 · 完整 Trace/Path · 完整 CFG/Source · 切换线程 · Memory map/Dump（D66/D64/D67 仅子集） |

## 2. 参考地图（须写清结构 · D35）

| 层 | 路径 / 符号 | 职责 |
|----|-------------|------|
| 命令入口 | `commands/cmd-debug-control.cpp`：`cbDebugInit` / `cbDebugAttach` / `cbDebugDetach` / `cbDebugStop` / `cbDebugRun`… | 用户命令 → 调试控制 |
| 附加 | `cbDebugAttach` → `init.attach=true` → `AttachDebugger(pid, true, fdProcessInfo, cbAttachDebugger)`（`debugger.cpp`≈3300） | 进调试会话；`KillOnExit=true` |
| 打开 | `cbDebugInit` → `InitDebugW(...)` | 创建并调试 |
| 脱离 | `cbDebugDetach` → `DetachDebuggerEx`；可先禁软件断点；插件 `CB_DETACH` | 与 `StopDebug` 路径区分 |
| 停住 | `cbPauseBreakpoint` 等 → `lock(WAITID_RUN)` | 暂停展示窗口 |
| 继续/步 | `cbDebugRun*` · `StepOver` / `StepIntoWow64`（Titan） | 运行控制 |
| 断点 | Titan `SetBPX`；命令 `docs/commands/breakpoint-control` | 软件/硬件断点族 |
| 上下文 | Titan `GetContextDataEx`；寄存器/反汇视图（GUI + Zydis） | 停住快照素材 |
| 失败 | Attach `false` → NTSTATUS；`STATUS_PORT_ALREADY_SET`「已在调试」；其后仍 `DbClose`/`CB_STOPDEBUG` 等收尾（P-A9） | 失败也要 teardown |

## 3. 流程说明（改后 · 强制）

### 3.1 主路径（附加已有进程）

```text
L-会话已锚定（Running）
  → 用户点「进入调试」（D43）
  → 工人线程 attach(pid, KillOnExit=false)（D40/D42 拷贝树）
  → DebugRunning 或首停直接 Paused
  → A 区：反汇 @ IP + 寄存器（D41）
  → continue 真接 → 再停刷新；step 可骨架（D43）
  → 主出口「脱离」：DetachDebuggerEx → 留活 → Disconnected + D17（D39）
  → 次出口「停止调试」：StopDebug（可杀）→ Disconnected
（断点 UI / Init / 扫：本刀不做，仍可见）
```

### 3.2 主路径（打开文件）

```text
选 exe → InitDebugW(file,cmd,dir) → 新进程调试会话
  → 同后：停住快照 / 断点 / 运行控制 / 脱离
```

（现 36A 仅记路径；本线接通后 pending 路径可消费为 Init。）

### 3.3 关键分叉

| 分叉 | 改后行为 |
|------|----------|
| Attach 失败 | 问题态 + 日志（含已在调试）；**不**进假 Paused；做 teardown（P-A9） |
| 目标已死 | 失效信号；清调试态（叠 P-A2） |
| 切到 B（L-扫描表） | 允许；扫继续规则见 D16；句柄策略见 P-B1（开扫线时细写） |
| UI 线程跑 DebugLoop | **禁止**（P-A6）；后端进程或明确磨合过的非 UI 线程 |

## 4. 本线交付 / 加厚排期 / 仍可见

### 4.1 本线要对齐的逻辑链（可多刀，但不许用「最小」冒充实齐）

| 序 | 对齐项 | 账本 | 宿主锚 | 第一刀 D41 |
|----|--------|------|--------|-----------|
| 1 | 进入调试会话（Attach；Init 后刀） | N-01 | AttachDebugger / InitDebugW | **本刀 Attach** |
| 2 | 态：`Running`→`DebugRunning`/`Paused` | 契约 P-A1 | WAITID_RUN | **本刀** |
| 3 | 停住快照：IP 反汇 + 寄存器 | N-04/12/29 | Zydis + GetContextDataEx | **本刀须 A 区可见**（50B） |
| 4 | 继续/步过 | 运行控制 | Run / StepOver | continue（D43）+ StepOver（D53 手测 OK） |
| 5 | 脱离诚实 | D39 | DetachDebuggerEx / StopDebug | **本刀** |
| 6 | 断点能停 | 断点族 | SetBPX | **D54 简单 SoftBP 手测 OK**；条件/HW 仍可见 |

### 4.2 本刀交付 / 本刀加厚 / 仍可见（D41）

| 档 | 内容 |
|----|------|
| **本刀交付** | vendor 拷贝接入（D42）；`DebugRunning`；入口「进入调试」（D43）；工人 `attach`；首停 A 区 **反汇@IP+寄存器**；**continue 真接**；step 骨架；`detach`/`stop`；失败 teardown |
| **本刀加厚（近·仍本线）** | step 手感；反汇跟随/滚动；模块名解析；N-06 日志面 |
| **仍可见未做** | 【NovusDbg】条件/HW · DLL Init · N-10 Source · Graph/Trace…（D15 灰锚） |

### 4.3 仍可见未做（禁止当砍）

见上表「仍可见」；账本全集不因本刀未做而消失（D11/D37）。

## 5. 冲突与优劣（本线相关）

| 点 | Novus | FL | 结论 |
|----|-------|-----|------|
| CPU/反汇 | 主场 | 亦有 | **用 Novus 线**（已拍）；FL 跳转过来 |
| 脱离语义 | Detach vs Stop；Attach KillOnExit=true | — | **D39**：产品 KillOnExit=false；两钮分出口（冲突选产品） |
| 与扫同时 | 调试暂停时读内存 | memscan | 差异线协作；策略开 L-扫描表时磨，不默双轨抢工 |

## 6. 坑（本线必读）

沿用会话契约：P-A1、P-A5、P-A6、P-A9；另：

| ID | 坑 | 缓解 |
|----|-----|------|
| P-D1 | `DetachOnAttach` 等引擎设置（`cbDebugAttach`） | 产品是否跟随宿主设置须写明 |
| P-D2 | 脚本执行中 `pauseAtAttach` | 无脚本阶段可忽略；有脚本后对齐 |
| P-D3 | 同进程 Titan 被当成终态 | **D40** 已标明过渡；文档/图禁止画成最终外进程已完成 |
| P-D4 | UI 线程 DebugLoop | **禁止**（P-A6）；只许工人线程 |

## 7. 待办方向

| 顺序 | 项 |
|------|-----|
| 0 | 本文落盘 |
| 1 | KillOnExit / Detach vs Stop → **D39 已拍** |
| 2 | P-A6 → **D40 过渡已拍**；D28 仍 parked |
| 3 | D44 拷贝+编通 → **已过**（`novus_engine` + smoke） |
| 4 | D44 编通已过；D49 扫手测 OK |
| 5 | D50 接壳 → **手测 OK**（[debug-shell-wire.md](debug-shell-wire.md)） |
| 6 | D53–D67 + D16 **手测 OK（子集）**；D68 Map/Dump 开搞 |
| — | 完整 Trace/CFG/exprfunc/MemoryBrowser 仍可见；D28 parked |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 47A：L-调试参考地图、流程说明、交付/仍可见、坑；非最小叙事 |
| 2026-12-12 | 48A-1/D39：双出口 + KillOnExit=false；关窗默认脱离 |
| 2026-12-12 | 49A/D40：同进程非 UI 工人线程过渡；backend-v0 回写 |
| 2026-12-12 | 50A+50B/D41：DebugRunning + 本刀 Zydis IP+regs |
| 2026-12-12 | D42：vendor 拷贝；隔离原仓；bug fix 回馈 |
| 2026-12-12 | D43：进入调试 + continue 真接；可开搞 |
| 2026-12-12 | D24 回写：现况对齐 D50 手测 OK |
| 2026-12-12 | D53：开磨 StepOver；切片 debug-step-over.md |
| 2026-12-12 | D53 ★A 开搞：闸上 StepOver + 二次停住；待手测 |
| 2026-12-12 | D53 手测 OK |
| 2026-12-12 | D54：开磨简单断点 UI；切片 debug-simple-bp.md |
| 2026-12-12 | D54 ★A 开搞：SoftBP 双击+列表+删；待手测 |
| 2026-12-12 | D54 手测 OK |
| 2026-12-12 | D55：开磨【NovusDbg】Init；切片 debug-init.md |
| 2026-12-12 | D55 ★A 开搞：InitDebugW+系统断；B 后刀；待手测 |
| 2026-12-12 | D55 ★A 手测 OK；★B cmdline/cwd 开搞 |
| 2026-12-12 | D55 ★B 手测 OK |
| 2026-12-12 | D56：开磨【NovusDbg】StepInto；切片 debug-step-into.md |
| 2026-12-12 | D56 ★A 开搞：StepInto 闸+工具栏；待手测 |
| 2026-12-12 | D56 手测 OK |
| 2026-12-12 | D16 专项手测 OK；D57 开磨条件断点 |
| 2026-12-12 | D57 ★C 开搞：`novus_expr` vendor ExpressionParser + SoftBP 条件；编通+smoke |
| 2026-12-12 | D57 ★C **手测 OK** |
| 2026-12-12 | P-cond-help 低优 parked；D58 开磨硬件断点 |
| 2026-12-12 | D58 ★A 开搞：执行型 HW；编通待手测 |
| 2026-12-12 | D58 ★A **手测 OK** |
| 2026-12-12 | D59 开磨写硬件断点；★A=WRITE+SIZE_1 |
| 2026-12-12 | D59 ★A 开搞；编通待手测 |
| 2026-12-12 | D59 ★A **手测 OK**；D60 开磨内存断点 |
| 2026-12-12 | D60 ★A 开搞；编通待手测 |
| 2026-12-12 | D60 ★A **手测 OK**；D61 开磨 DLL Init |
| 2026-12-13 | D61 ★A 开搞：InitDLLDebugW + RESOURCES + UI；待编通+手测 |
| 2026-12-13 | D61 ★A **手测 OK**；D62 开磨 Mem-R |
| 2026-12-13 | D62+D63 同批开搞：Mem-R/X + HW size 1/2/4/8；待手测 |
| 2026-12-13 | D62/D63 **手测 OK**；D64 开磨同批 ★A+B+C |
| 2026-12-13 | D64 用户「A到F 全搞」；码编通待手测 |
| 2026-12-13 | D64 A–F **手测 OK** |
| 2026-12-13 | D65/D66 **手测 OK**；文档强制对照表（子集≠全集）；D67 ★A+B+C 开搞 |
| 2026-12-13 | D67 **手测 OK**；[doc-writing-rules.md](doc-writing-rules.md) 落盘；D68 Map+Dump 开搞 |
