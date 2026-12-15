# Novus → NovusLab · 调试核心思路（G1）

> 服务 NovusLab（D8/D9/D21/D29）· 非 x64dbg 全书  
> 结构：现况 · 核心思路（保真）· NovusLab 切开 · 待办方向（D30）  
> 索引：[core-tech-doc-index.md](core-tech-doc-index.md) · 复用边界：[core-tech-reuse-boundary.md](core-tech-reuse-boundary.md)（G3）

## 1. 现况

| 项 | 事实 |
|----|------|
| 宿主仓 | `D:\code\NovusDbg`（x64dbg 血统） |
| 调试主场 | `src/dbg/`：`debugger.cpp`、`commands/cmd-debug-control.cpp`、`x64dbg.cpp` 命令表 |
| 引擎依赖 | TitanEngine（`InitDebugW` / `AttachDebugger` / `StopDebug` / `TitanOpenProcess`）；反汇 Zydis；汇编 XEDParse/asmjit（见 `docs/introduction/Feature-set.md`） |
| Titan 头 | `src/dbg/TitanEngine/TitanEngine.h`（亦有 third_party 副本，以 dbg 侧为准） |
| 用户可见能力 | Feature-set + `docs/gui/views` + `docs/commands/**` |
| 与 WC | `docs/WindowCommon.md`；Path/PE 薄插件 |
| **NovusLab** | 壳 Qt 已起；**D33 进程锚定**（35A）：WinAPI 枚举/查询真 pid·路径·arch，**不**调用 `AttachDebugger`；打开文件（36A）只记路径、**不**调用 `InitDebugW`；外进程调试后端未建；传输 D28 parked |

## 2. 核心思路（保真 · 可读符号）

### 2.1 两种进入调试会话

| 路径 | 命令/入口（源码） | 含义 |
|------|-------------------|------|
| 打开文件调试 | `InitDebug` / `init` → `cbDebugInit` → `InitDebugW(...)`（`debugger.cpp` / `x64dbg.cpp`） | 创建并调试新进程 |
| 附加已有进程 | `attach` → `AttachDebugger(...)` + `cbAttachDebugger` | 附加 PID |

插件回调序：`CB_INITDEBUG` →（附加时）`CB_ATTACH` 等（`_plugins.h` / `plugin_loader.cpp`）。

#### 2.1′ 签名要点（附加前必读）

锚：`NovusDbg/src/dbg/TitanEngine/TitanEngine.h`

| API | 签名（节录） | 要点 |
|-----|--------------|------|
| 打开调试 | `PROCESS_INFORMATION* InitDebugW(const wchar_t* szFileName, const wchar_t* szCommandLine, const wchar_t* szCurrentFolder)` | 返回进程信息指针；失败路径以调用点为准 |
| 附加 | `bool AttachDebugger(DWORD ProcessId, bool KillOnExit, LPVOID DebugInfo, TITANCALLBACK CallBack)` | `ProcessId`=目标；`KillOnExit` 宿主调用见下；`DebugInfo` 常接 `PROCESS_INFORMATION*`；`CallBack` 附加完成回调 |
| 停止 | `bool StopDebug()` | 结束调试会话 |

宿主附加调用点（`debugger.cpp` ≈3300）：

```text
AttachDebugger(init->pid, true, fdProcessInfo, cbAttachDebugger)
```

→ `KillOnExit=true`；`DebugInfo=fdProcessInfo`；回调 `cbAttachDebugger`（同文件 ≈2485）。  
`AttachDebugger` 返回 `false` ⇒ **未进入**可停住调试会话（会话条应失败/问题态，禁止假成功）。

#### 2.1″ 脱离（双出口 · D39）

| 步骤 | 符号/位置 | 含义 |
|------|-----------|------|
| **脱离（留活）** | `cbDebugDetach` → `DetachDebuggerEx`（先禁软件断点；`CB_DETACH`） | 目标继续跑；DebugLoop 收束 |
| **停止调试（可杀）** | `cbDebugStop` → `StopDebug()`；等线程；≥300ms 可 `TerminateProcess` | 结束会话；常杀目标 |
| 插件/收尾 | `CB_STOPDEBUG` 等（`debugger.cpp` Attach 失败路径亦见） | 失败也要 teardown（P-A9） |
| KillOnExit | 宿主 Attach 传 `true` → `DebugSetProcessKillOnExit`；**NovusLab Attach 传 `false`（D39）** | 关调试器是否连带杀目标 |

NovusLab 产品（D39）：协议须能区分 **detach（留活）** 与 **stop（可杀）**，禁止把壳「脱离」单绑 `StopDebug`。关窗默认走脱离。Init 打开的进程主结束用 Stop。壳 D17 最后一帧只读另议 UX，不替代引擎出口。

### 2.2 进程句柄与读内存

- 调试器侧常用 **TitanOpenProcess**（非裸 `OpenProcess` 唯一路径）拿查询/读权限（如 `debugger.cpp` 内多处）。  
- 「能看见进程」≠「已进入可停住调试会话」——会话要以调试循环/暂停事件为准。

### 2.3 停住后用户需要的最小快照（对齐 M0 A 子集）

| 用户要看见 | 对应能力账本 | 宿主侧概念 |
|------------|--------------|------------|
| 在哪停住 | N-04 / N-29 | IP/RIP + 反汇窗口 |
| 寄存器 | N-12 | 上下文相关寄存器视图 |
| 断点 | 账本断点族 | `SetBPX` 等（`docs/commands/breakpoint-control`） |

条件断点/追踪/图等：**账本保留可见**（D11/D37）；按 **阶段** 加厚对齐 Novus，禁止「最小做完即删项」。排期见能力账本状态列。

### 2.4 和「只 OpenProcess」的差别（保真）

| 只 OpenProcess 读内存 | Novus 调试会话 |
|----------------------|----------------|
| 可枚举/读（视权限） | 可断点、单步、异常、插件回调 |
| 无「暂停在某条指令」契约 | 有 debug event 驱动的停住 |

#### 2.4′ 分界验收（给 D23）

| 档 | 交付物 | 验收句（手测） |
|----|--------|----------------|
| **进程锚定**（可先同进程） | 会话条真 `pid` / 路径 / arch；失败有问题态 | 「附加」后会话条不是假桩数字；失败不显示 Running |
| **真调试会话** | 后端能 `stopped{rip,regs}`（或等价） | 能在简单断点停住并看见 IP+寄存器 |

→ 锚定 **≠** 调试器。A 最小停住必须走上调试后端（Titan/自研等价）。

### 2.5 壳 SessionPhase ↔ 宿主态（映射表）

> **SSOT 会话契约**：[novuslab-session-contract.md](novuslab-session-contract.md)（含坑账本 P-A\*）。  
> **禁止**把壳当前 `Running`（已锚定）理解成宿主 `bIsDebugging`（已在调试）——见契约 P-A1。

壳：`NovusLab/src/SessionState.h` · `SessionPhase`  
宿主：`debugger.cpp` — `bIsDebugging`、`hDebugLoopThread`、`WAITID_RUN` lock

| 壳 Phase（现） | 产品语义（现） | 宿主侧（将来真调试时） | 备注 |
|----------------|----------------|------------------------|------|
| `Detached` | 未附加；可有 pending 路径旁注 | 无调试会话 | 36A 路径 ≠ InitDebugW |
| `Attaching` | 选进程 / 查询中 | 调用 `AttachDebugger`/`InitDebugW` 至回调前 | 可失败回 Detached |
| `Running` | **已锚定**（文案：运行（已锚定）） | （无） | **≠** 调试；D41 |
| `DebugRunning` | **调试在跑**（D41） | `bIsDebugging` 且未暂停 | 禁止复用裸 `Running` |
| `Paused` | **调试停住** + 反汇/寄存器（D41 本刀须可见） | 调试事件停住 / `WAITID_RUN` | 锚定成功禁止进此态 |
| `Disconnected` | 断开只读帧（D17） | `StopDebug` 之后 | 引擎已无会话 |

映射是 **分阶段产品对照**；真值表与坑以会话契约为准。

## 3. NovusLab 切开

| 放哪 | 内容 |
|------|------|
| **壳（Qt 会话）** | 附加 UI、会话条态、模式 A 布局、灰锚、失败/断开文案（已有骨架） |
| **调试后端（外进程 · D21）** | Init/Attach、断点、continue/step、`stopped{rip,regs}`（见 `NovusLab/protocols/backend-v0.md`） |
| **可复用** | Titan/Zydis 等经后端封装；WC `wc_pe` 走检视 W，不塞进调试窗嵌 HWND |
| **禁止** | HWND 嵌 Novus 主窗（D8）；在壳 UI 线程跑完整 DebugLoop |

```text
NovusLab 壳  --(协议, D28 未定)-->  调试后端  --Titan/引擎-->  目标进程
     ^ 会话条 / A 视图消费 stopped 快照
```

**复用边界**：总表见 [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md)（G3）。本侧摘要：

| 复用 | 自研（壳） | 禁止 |
|------|------------|------|
| 后端内调试引擎 | 会话态、模式 UX、协议客户端 | 嵌 Novus GUI |

### 3′ 协议消息 ↔ 符号

| `backend-v0` | 宿主/Titan 锚 |
|--------------|---------------|
| `attach { path\|pid }` | `InitDebugW` 或 `AttachDebugger`；锚定档可先 WinAPI 枚举+OpenProcess（须文档标明待迁） |
| `detach` | `StopDebug` + `CB_STOPDEBUG` |
| `pause` / `continue` / `stepOver` | 运行控制命令族（停住刀再细锚） |
| `setBp { addr }` | 简单断点命令族 |
| `stopped { rip, regs }` | 暂停路径产出的快照（对齐 §2.3） |
| `log` / `error` | 会话日志；附加 `false` → error/问题态 |

## 4. 待办方向

| 顺序 | 项 | 账本 |
|------|-----|------|
| 0 | G1 + 会话契约 | D32/D36 |
| 1 | 锚定已编；阶段 A **D50 手测 OK**（反汇/寄存器/出口） | D23/D50 |
| 2 | 加厚：条件 D57★C + 执行型 HW D58★A **手测 OK**；写断/符号仍可见；传输 D28 parked | D28 |
| 3 | 阶段 B：D49/D51/D52 手测 OK；下一刀调试加厚；W 后插 | D23 |
| — | 账本「后」项阶段外仍可见 | D11 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 初版：四块结构；符号锚 debugger/x64dbg/Feature-set |
| 2026-12-12 | 33A 加厚：签名/脱离/Phase 映射/分界验收/协议锚；G3 交叉引用 |
| 2026-12-12 | D33/35A 现况：锚定用 WinAPI；对照但不调用 Titan Attach/Init（D35 出处） |
| 2026-12-12 | §2.5 改口：Running=已锚定≠bIsDebugging；契约文见 novuslab-session-contract |
