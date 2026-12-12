# L-调试 · 对齐 Novus（能力线展开 · 47A）

> **线**：差异线（主参考 NovusDbg）；与 L-扫描表并列挂在 **L-会话** 上（D38）。  
> **方法**：按阶段加厚对齐参考（D37），禁止「最小做完即收口」；须含 **流程说明**。  
> 父： [novuslab-capability-lines.md](novuslab-capability-lines.md) · G1 · 会话契约 · 能力账本 A  
> **现况**：壳有调试模式皮；会话仅 **锚定**；**未**进入 Titan 调试会话。

## 1. 现况

| 项 | 事实 |
|----|------|
| NovusLab | `DebugModePage` 骨架；运行控制三键禁用；无 `stopped` 快照 |
| 会话 | D33 `Running`=锚定；D41 `DebugRunning`；`Paused`=调试停住；D43 入口+continue |
| 宿主仓 | `D:\code\NovusDbg` · `src/dbg/` |
| 协议 | `backend-v0`：attach/init/detach/stop/…；**D40** 工人线程过渡；D28 parked |
| 第一刀（D41） | 真 attach + 首停 **Zydis 反汇+寄存器** + D39 出口；断点 UI/Init/扫不做 |
| 链库（D42） | **vendor 拷贝** Titan+zydis（不外指改 Novus 主树）；bug 优先回馈原仓 |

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
| 4 | 继续/步过 | 运行控制 | Run / StepOver | **continue 真接**（D43）；step 骨架 |
| 5 | 脱离诚实 | D39 | DetachDebuggerEx / StopDebug | **本刀** |
| 6 | 断点能停 | 断点族 | SetBPX | **不做**（仍可见） |

### 4.2 本刀交付 / 本刀加厚 / 仍可见（D41）

| 档 | 内容 |
|----|------|
| **本刀交付** | vendor 拷贝接入（D42）；`DebugRunning`；入口「进入调试」（D43）；工人 `attach`；首停 A 区 **反汇@IP+寄存器**；**continue 真接**；step 骨架；`detach`/`stop`；失败 teardown |
| **本刀加厚（近·仍本线）** | step 手感；反汇跟随/滚动；模块名解析；N-06 日志面 |
| **仍可见未做** | 断点 UI · Init 打开调试 · N-10 Source · N-27 条件断点 · Graph/Trace/脚本…（D15 灰锚） |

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
| 4 | D44 编通已过；D49 扫已接 |
| 5 | D50/64A 接壳 → **已接编过**（[debug-shell-wire.md](debug-shell-wire.md)）；待手测 |
| — | 手测不急 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 47A：L-调试参考地图、流程说明、交付/仍可见、坑；非最小叙事 |
| 2026-12-12 | 48A-1/D39：双出口 + KillOnExit=false；关窗默认脱离 |
| 2026-12-12 | 49A/D40：同进程非 UI 工人线程过渡；backend-v0 回写 |
| 2026-12-12 | 50A+50B/D41：DebugRunning + 本刀 Zydis IP+regs |
| 2026-12-12 | D42：vendor 拷贝；隔离原仓；bug fix 回馈 |
| 2026-12-12 | D43：进入调试 + continue 真接；可开搞 |
