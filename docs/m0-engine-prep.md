# NovusLab · M0 引擎对接准备（细案）

> 磨合确认：2026-12-11 · 原则 **D23** · A 形态 **D24** · 文档先行 **D25** · 功能刀驱动 **D26**  
> 相关：[product-decision-ledger.md](product-decision-ledger.md) · [milestone-M0.md](milestone-M0.md) · [../NovusLab/protocols/backend-v0.md](../NovusLab/protocols/backend-v0.md)

## 0. 硬原则（先读这个）

| # | 原则 | 含义 |
|---|------|------|
| P1 | **能用别人核心就用别人核心** | NovusDbg / ForgeLab 已踩过坑；默认复用，不重写调试器/扫描栈 |
| P2 | **用不了就改适配，不改心智** | 优先改：薄宿主、假 ProgressBar、IPC 外壳、参数面；少改算法内核 |
| P3 | **接口面向「可插核心」** | 壳只认 NovusLab 协议；背后实现可换（真 Novus / 真 FL / 将来自研） |
| P4 | **迫不得已才自研最小块** | 须书面写清：试过哪条复用路径、卡在哪、为何不可接受；再开自研（对齐 D9） |
| P5 | **UI/UX 与兼容问题改我们的壳** | 为对齐两端行为/完成定义，改 NovusLab 交互与协议，不强迫两端 GUI 嵌进来（D8） |
| P6 | **不嵌 HWND** | 对接 = 库 / 外进程 / IPC；≠ 嵌 Novus/ForgeLab 主窗 |

**禁止**：为「干净」默认自研扫描/调试；为快在壳里复刻半套 CE/x64dbg；未写失败记录就跳到自研。

---

## 1. 仓与产物地图（本机约定）

```text
E:\code\
  WindowCommon\     ← 共享核 + NovusLab 壳（本仓）
  NovusDbg\         ← A 引擎来源（dbg + bridge + nvheadless）
  ForgeLab\         ← B 引擎来源（memscan / addresslist / …）
```

| 角色 | 路径 / 产物 | 备注 |
|------|-------------|------|
| 产品壳 | `WindowCommon/NovusLab/` → `NovusLab.exe` | Qt+MSVC；会话与 A/B/W UI |
| 共享检视 | `wc_pe_*` / `wc_path_*` / `wc_api_*` | W 模式优先直连；不必经两大仓 |
| A 后端（目标） | `NovusDbg/bin/x64/nvheadless.exe`（+ `bridge`/`dbg` DLL 同目录依赖） | 已有 headless；stdin 命令环 |
| B 后端（目标） | 待立：`nl_scan_worker`（名暂定）——**内部优先调 FL 扫描核心** | 不是「另写一套 memscan」为默认 |
| FL 扫描核心 | `ForgeLab/ForgeLab/memscan.pas` → `TMemScan` | `FirstScan` / `NextScan` / `TerminateScan` |
| FL 地址表核心 | `ForgeLab/ForgeLab/addresslist.pas` 等 | M0 表：加项/改值/冻结 |
| FL 远程内存面 | `ForgeLab/ForgeLab/flserver/` | 进程/RPM/VQE 等 CMD_*；**不是**完整 memscan UI，可作旁路或拼装料 |
| 驱动扫描 | `FLKernel/memscan.*` | **M0 禁止默认依赖**（F-15=后） |

---

## 2. 碰 / 不碰

### 2.1 允许碰（M0 准备与实现）

| 层 | 允许 | 目的 |
|----|------|------|
| NovusLab 壳 | 客户端去桩、协议、会话、W←`wc_pe` | 产品面 |
| NovusLab 协议 | `backend-v0` 消息冻结与版本字段 | 稳定契约 |
| Novus `src/headless` | 必要时加 JSONL/管道适配（**薄**） | 让壳好连；核心仍走 `Dbg*` |
| Novus `bridge` / `dbg` **调用面** | `DbgCmdExec(Direct)`、`DbgMemRead`、`DbgGetRegDumpEx`、`DbgDisasmFastAt`、`attach` 命令 | 复用已踩坑引擎 |
| ForgeLab `TMemScan` 调用链 | 无头宿主 / 假 `TCustomProgressbar` / 抽出可链单元 | 复用扫描核心 |
| ForgeLab `addresslist` 最小操作 | 加地址、写值、freeze | M0 表闭环 |
| WindowCommon | `wc_pe` 接入 W；文档与脚本 | 检视 |

### 2.2 默认不碰（M0）

| 层 | 原因 |
|----|------|
| Novus `src/gui` 大改 / 嵌窗 | D8；壳自有 UI |
| ForgeLab 主窗 LCL 皮、整包嵌入 | 同左 |
| `FLKernel` / FLVM / 驱动开箱 | 账本「后」；签名与策略税 |
| 重写 Zydis/Titan/反汇主场 | A 核心已在 Novus |
| 重写 `TMemScan` 算法当默认 | 违反 P1；仅 P4 闸门后 |
| Graph/Source/SEH/Trace/Lua/AA 全集 | 明确不进 M0 |

---

## 3. A 链 · 调试后端（P1）——已拍板形态

**形态（D24）**：壳 **子进程** 拉起 `nvheadless`（或同源 headless 包装），经 **薄 IPC** 对话；不把 `dbg` 链进 `NovusLab.exe` 进程（降崩溃面、符合 D21）。

### 3.1 已存在能力（证据）

| 事实 | 位置 |
|------|------|
| Headless 目标产物名 `nvheadless` | `NovusDbg/CMakeLists.txt` Target headless |
| 本机已有 | `NovusDbg/bin/x64/nvheadless.exe` |
| `BridgeIsHeadless` | `bridgemain.h` |
| 启动：`BridgeInit` → `BridgeStart`；调试：`DbgInitBlocking` | `src/headless/headless.cpp` |
| 命令环：stdin 一行 → 脚本/`DbgCmdExecDirect` 队列 | 同文件 command loop |
| 附加 | `dbg/commands/cmd-debug-control.cpp` → `cbDebugAttach` |
| 寄存器 | `DbgGetRegDumpEx` |
| 反汇 | `DbgDisasmAt` / `DbgDisasmFastAt` |
| 读写内存 | `DbgMemRead` / `DbgMemWrite` |

### 3.2 M0 需要的命令子集（壳协议 → Novus）

| 壳协议（backend-v0） | 拟落到 Novus 的方式 | M0 |
|---------------------|---------------------|----|
| `attach {pid\|path}` | `attach` / 打开文件类命令（以 Novus 现网命令名为准，对接时对照 `cbDebugAttach`） | 必 |
| `detach` | detach / stop 类命令 | 必 |
| `pause` / `continue` / `stepOver` | 对应 debug control 命令 | 必 |
| `setBp {addr}` | 设断点命令（简单地址断） | 必 |
| ← `stopped {rip, regs}` | 监听暂停态 + `DbgGetRegDumpEx` | 必 |
| ← `disasm {addr, count}` 或塞进 stopped | `DbgDisasmFastAt` 循环 | 必（A 子集） |
| ← `log` / `error` | headless stdout/stderr 解析或桥接日志 | 必 |

### 3.3 适配工作分层（后续展开用）

```text
L0  现状：nvheadless stdin 文本命令 + stdout
L1  适配（优先）：壳侧 DebugBackendClient 把 JSON 译成 Novus 命令行；解析 stdout/状态行
L2  若 L1 不够稳：在 headless 旁加 --nl-pipe JSONL 模式（仍调 Dbg*，不改 dbg 内核）
L3  迫不得已：自研调试后端 ← 须 P4 失败记录（预期 M0 不走）
```

### 3.4 A 冒烟（后端单测，不经完整壳）

1. 启动 `nvheadless`（工作目录为其 `bin/x64`，保证 DLL 可找）。  
2. stdin：附加记事本或自备靶 → `DbgIsDebugging` 类状态可见。  
3. 设一地址断 / 跑到暂停 → 能读 CIP + 若干寄存器。  
4. `DbgDisasmFastAt(cip)` 至少 1 条可读助记符。  
5. detach / exit 干净退出。

### 3.5 便携清单（A）

- `nvheadless.exe` + Novus 同目录已有依赖（`bridge`/`dbg` 等，以实际加载为准）  
- 用户目录策略：可用 headless 已有 startup `userDirectory`，勿写死本机盘符  
- 换机：与 NovusDbg 发布纪律对齐；壳文档只记「相对 `../NovusDbg/bin/x64`」探测顺序

---

## 4. B 链 · 扫描 worker（P3）——核心优先

### 4.1 目标（M0 完成定义）

真精确值扫描 → 结果列表 → 至少一项进地址表 → 改值或锁定；扫中切 A 时扫描继续（D16）。  
**引擎默认 = ForgeLab 扫描/表核心**，不是默认自研扫。

### 4.2 核心证据

| 事实 | 含义 |
|------|------|
| `TMemScan.FirstScan` / `NextScan` / `TerminateScan` | 扫描主 API |
| `constructor TMemScan.create(progressbar: TCustomProgressbar)` | **绑了一个 ProgressBar**——无头化时要假控件或改构造适配，而不是重写扫描 |
| `memscan.pas` uses 含 forms/ComCtrls/Lua… | 直接「单文件抽进 MSVC」不现实；要 **Lazarus/FL 工具链上的无头宿主** 或 **缩小依赖面的适配工程** |
| `addresslist.pas` 等 | 表与冻结 |
| `flserver` `CMD_READPROCESSMEMORY` 等 | 远程内存原语；可辅助，但 **不等于** 已复用 `TMemScan` 坑位（对齐、保存区、多线程扫等） |

### 4.3 复用路径（按优先级试 · 记下成败）

| 次序 | 路径 | 做法 | 成功长相 | 失败则 |
|------|------|------|----------|--------|
| **B1** | FL 无头宿主调 `TMemScan` | 小 Lazarus/FL 工程：假 `TCustomProgressbar`，进程内 `FirstScan`，stdout/管道吐 hits | worker exe 能对指定 pid 精确值扫出真实地址 | → B2 |
| **B2** | 寄生已编译 FL + 最小自动化 | 官方/自有 Lua 或 IPC 驱动现有引擎（仍不嵌主窗当产品 UI） | 同左，依赖可接受 | → B3 |
| **B3** | flserver 内存面 + **仍调用** FL 侧扫描逻辑（若可链） | 扩展/插件式，避免只手写扫循环却宣称「复用 FL」 | 扫描语义与 FL 一致 | → B4 |
| **B4** | **迫不得已** 最小自研精确值 worker | OpenProcess + VQE + RPM；协议不变 | 仅当 B1–B3 有书面失败记录 | 账本标「临时块」，FL 复用仍 open |

**命名纪律**：B4 落地时文档须写 `TEMPORARY_OWN_SCAN` + 失败摘要；壳协议不变，便于日后换回 FL 核心。

### 4.4 壳协议 ↔ 扫描核心

| 壳协议 | 核心侧 |
|--------|--------|
| `scanExact { pid, value, type }` | `FirstScan` 精确值 + 对应 `TVariableType` |
| `cancel` | `TerminateScan` |
| ← `progress` | ProgressBar/回调百分比或 foundcount（D16 切 A 仍推） |
| ← `hits[]` / `done` | 结果枚举 |
| `tableAdd` / `tableSet` / `tableFreeze`（建议补进 v0） | addresslist 最小操作 |
| `writeMem` | FL 写内存路径（与表改值一致） |

### 4.5 B 冒烟

1. 靶进程（自写小程序固定 `int` 或记事本慎用）写入已知值。  
2. worker：`scanExact` → hits 含该地址。  
3. `tableAdd` + 改值或 freeze → 靶内值变化或锁定。  
4. 扫中发送「壳切 A」模拟：仍收 `progress`/`done`。  
5. cancel 能停。

### 4.6 便携清单（B）

- `nl_scan_worker`（或 FL 无头 exe）+ 其运行时（按 B1/B2 实际）  
- **不要**默认打包 `FLDRV64.sys` 才能做 M0 精确值  
- 与 ForgeLab `pack-release` / 换机文档交叉引用，避免只本机绿

---

## 5. 共用会话（A×B）

| 规则 | 说明 |
|------|------|
| 一个 `SessionState` | 同一 pid / 路径 / 架构 |
| 附加 | 壳发起；A 后端 attach；B worker `openProcess(pid)`（或等价） |
| 切模式 | 不重附加；只换 UI |
| 扫中切 A | B 进程继续；底栏任务态（D16） |
| 断开 | 两后端都 detach；UI 最后一帧只读（D17） |

**完成定义**：结果表已显示 = M0「真扫」已交付；「FL 全功能 memscan UI」是加厚，不是 M0 没讲完（账本 F-03 全集仍可见为灰锚/近）。

---

## 6. W 链（轻）

| 项 | 做法 |
|----|------|
| PE 概览 | NovusLab 直链 `wc_pe_parse_file` / memory；不经 Novus/FL |
| Path / API | M0 可灰锚；能力在账本 W-02/W-03 |

---

## 7. 协议（传输拍板建议）

详见 [`../NovusLab/protocols/backend-v0.md`](../NovusLab/protocols/backend-v0.md)（已加细）。

| 项 | M0 建议 |
|----|---------|
| 成帧 | **JSON Lines**（一行一 JSON，UTF-8） |
| 传输 | **命名管道**优先（`\\.\pipe\NovusLab.Debug.v0` / `...\Scan.v0`）；调试阶段允许 headless **stdio** 过渡 |
| 版本 | 每条含 `"v":0` |
| 关联 | `"id"` 请求 / `"ref"` 响应 |

---

## 8. 功能刀顺序（驱动架构 · 已拍板）

> **方法**：磨合/实现都按**用户可感功能**切片；无头/管道/worker 只是某刀的实现手段，**不单列里程碑**。  
> 功能有了，壳自然跟随接上（D26）。

```text
F1  附加 / 脱离会话（真）          ← 脊柱；顺带：A 后端存活 + Session 真 pid
F2  A：断点停 + IP 反汇 + 寄存器   ← 顺带：更多 Novus 命令 / Debug 页绑 stopped
F3  B：精确值扫 → 表 → 改值/锁     ← 顺带：挂 FL 扫描/表核心（进程形态服务本刀）
F4  B：扫中切 A（D16）             ← 顺带：异步 progress（补强 F3，不是新事业）
F5  W：PE 一屏可读                 ← 壳链 wc_pe；可与 F1 之后任意并行
壳态收尾  断开只读 / 横幅 / 灰锚等随 F1–F3 补勾 M0 清单
```

编码纪律：

- 开 F1/F2 时用现成 `nvheadless`——因为**附加/停下**需要它，不是先完成「无头工程」。
- 开 F3 时优先挂 `TMemScan`/表；成败写入 §9 刺探日志；**未刺探失败前不开自研扫（B4）**。
- 换机便携说明随各刀首次真产物补进 `cross-machine-novuslab.md`。

### 8.1 F1 附加 / 脱离（下一实现刀 · D27–D28）

**手测完成定义**

1. 简易进程列表选出进程 → 会话条为真 pid / 路径（非桩 1000）。  
2. 附加失败（拒权 / 架构不符等）→ 底栏问题，相位回未附加。  
3. 脱离 → 断开只读 + 可重新附加。  
4. 本刀不要求：反汇/寄存器（F2）、扫描（F3）。

**壳**

| 项 | 约定 |
|----|------|
| 选程 | 名 + pid，可过滤（D27）；空态主行动「附加进程」打开此对话框 |
| 打开文件 | 保留；走同一 Session + 调试后端打开/调试文件路径 |
| Session | 去掉同步假成功；Attaching → 成功 Running/Paused 或 `markAttachFailed` |

**顺带架构（仅服务 F1）**

- 拉起/复用 `nvheadless`；stdin 或薄适配发 `attach <pid>` / detach（Novus `cbDebugAttach`）。  
- `DebugBackendClient`：本刀至少 `ready` / `attach` / `detach` / `attached` / `error`。  
- 不单立无头仓库；不接扫描 worker。

---

## 9. 附录 · 刺探日志（留给后续填写）

| 日 | 路径 | 结果 | 卡点 | 下一步 |
|----|------|------|------|--------|
| （空） | B1… | | | |

| 日 | 路径 | 结果 | 卡点 | 下一步 |
|----|------|------|------|--------|
| （空） | A-L1… | | | |

---

## 10. 文档索引

| 文档 | 用途 |
|------|------|
| 本文件 | 引擎准备 SSOT |
| [backend-v0.md](../NovusLab/protocols/backend-v0.md) | 消息契约 |
| [milestone-M0.md](milestone-M0.md) | 手测完成定义 |
| [capability-ledger-A-novus.md](capability-ledger-A-novus.md) | A 防丢 |
| [capability-ledger-B-forgelab.md](capability-ledger-B-forgelab.md) | B 防丢 |
| [cross-machine-novuslab.md](cross-machine-novuslab.md) | 壳换机 |
| ForgeLab `OWN-BRAND.md` / 换机文档 | B 便携 |
| NovusDbg `docs/WindowCommon.md` | 相对路径 |
