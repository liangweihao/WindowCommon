# L-检视 · WindowCommon PE / Path / CAP-A（能力线展开）

> **线**：后插 · 非主链权重（D23）；挂在 **L-会话** 上，与 L-调试 / L-扫描表并列（D38）。  
> **UI**：NovusLab **Qt 自绘**三块；**不**以 `wc_path_ui_show` Win32 面板当主皮。  
> **方法**：D37 阶段加厚；须含流程说明；禁止假完整。  
> 父：[novuslab-capability-lines.md](novuslab-capability-lines.md) · W-01/02/03 · [G3](core-tech-reuse-boundary.md)  
> **现况（2026-12-12 晚）**：I1–I3 已接码；手测暴露：**API 开录后点目标窗易「卡死」**（默认 user32 探针风暴 + V2 命中闸）；**PE 须进 W 或靠会话路径自动灌**（曾文档仍写桩 → 假完整）。I4 parked。  

## 1. 现况

| 项 | 事实 |
|----|------|
| NovusLab W | `loadPeFile`→`wc_pe_*`；进 W / 锚定后 `tryLoadPeFromSession` 自动灌 exe/dll |
| PE 核 | `wc_pe.h` · 已链 `WindowCommon_static`（C2） |
| HostOps | `InspectHostBridge`；调试起装 / 结束卸 |
| API | I3 α `SetBPX`；命中 V2 停住；**默认表已撤高频 user32**（防点窗卡死） |
| Path | I4 parked；点之诚实失败 |
| D50 | Titan 直调仍在；参考插件 `novus_path` |

## 2. 总流程说明（改后）

```text
进 W
  → W-01：有路径则 PE 一屏（可与是否调试无关）
  → W-02 / W-03：仅当「已调试」且 HostOps 适配就绪
       否则横幅：先进入调试 / Host 未就绪（禁止空表假装在录）
仅锚定（Running）≠ 可 Path/API
```

## 3. W-01 · PE（`wc_pe_*`）· 无 Host

### 3.1 流程

```text
选文件 或 会话 path
  → wc_pe_parse_file / parse_memory
  → 一屏字段 + format_summary
  → 失败：问题态 + status_string / last_error
```

### 3.2 一屏字段

| ID | 可见 | 来源 | 首版 |
|----|------|------|------|
| P1 | 架构 x86/x64 | `is_64bit` / `machine` | ★ |
| P2 | 入口 RVA | `entry_point_rva` | ★ |
| P3 | ImageBase | `image_base` | ★ |
| P4 | SizeOfImage | `size_of_image` | ★ |
| P5 | 节区数 | `number_of_sections` | ★ |
| P6 | 节区摘要 | `sections_brief` | ★ |
| P7 | 导入 DLL 数 | `import_dll_count`（只计数） | ★ |
| P8 | Subsystem / 对齐 | 次要可折 | 次 |
| P9 | 摘要行 | `wc_pe_format_summary` | ★ |
| — | 完整 Import/Export 遍历 | 安全边界不做 | 仍可见·后 |

### 3.3 参考地图

| 符号 | 职责 |
|------|------|
| `wc_pe_parse_file` / `wc_pe_parse_memory` | 解析 |
| `WC_PeInfo` | 字段袋 |
| `wc_pe_format_summary` | 一行摘要 |
| pe-parse（third_party） | 引擎；不深爬坏目录 |

---

## 4. W-02 · Path（`wc_path_*`）

### 4.1 心智

开录 → 灌步(可多次) → 停；空 trace ≈ 忘灌步（`WC_PATH_ERR_EMPTY_TRACE`）。

### 4.2 流程

```text
HostOps 已装 && is_debugging
  → start（TraceSetStepFilter + StartTraceRecording）
  → go（pause if needed + ticnd）
  → stop（StopTraceRecording）
  → 展示 snapshot；可选打开 trace 文件（壳降级资源管理器）
```

### 4.3 字段 / 控件

| ID | 可见 | 来源 | 首版 |
|----|------|------|------|
| T1 | 相位 Idle/Recording | `WC_PathPhase` | ★ |
| T2 | 灌步累计 / 批次数 | `go_steps_requested` · `go_batches` | ★ |
| T3 | trace 路径 | `trace_path` | ★ |
| T4 | 字节数 + 空壳警告 | `trace_bytes` | ★ |
| T5 | 提示 | `last_hint` | ★ |
| T6 | 开录 / 灌步 / 停 | `start` / `go` / `stop` | ★ |
| T7 | 未调试 / 无 Host 横幅 | 错误码 | ★ |

### 4.4 核心发出的命令串（真值 · 供适配）

| 时机 | `exec_direct` / `exec_async` |
|------|------------------------------|
| start | `TraceSetStepFilter user` · `StartTraceRecording "<path>"` |
| go | （先 pause）· `TraceSetStepFilter user` · **async** `ticnd 0, N` |
| stop | `StopTraceRecording` · `TraceSetStepFilter none` |

---

## 5. W-03 · API 时间线 CAP-A（`wc_api_*`）

### 5.1 心智

开 API 录 / 停；默认课堂白名单 + `only_from_app`（软过滤可在 hit 侧）。

### 5.2 流程

```text
HostOps && 调试中
  → start（种 BP）→ 命中 → wc_api_on_hit → 环
  → 列表 event_at / format_event_line
  → stop（clear_all_api_bps）
```

### 5.3 字段 / 控件

| ID | 可见 | 来源 | 首版 |
|----|------|------|------|
| A1 | 相位 | `WC_ApiPhase` | ★ |
| A2 | 事件行 | `seq` · `tick_ms` · `api` · `from_mod` · `ret_addr` | ★ |
| A3 | 统计 | `event_count` · `ring_count` · `bp_ok/fail` · `hit_raw/skipped` | ★ |
| A4 | 提示 | `last_hint` | ★ |
| A5 | 开录 / 停 / 清空 | `start` / `stop` / `clear_events` | ★ |
| A6 | 默认探针说明 | `wc_api_default_probes` | 文档★；UI 可次 |
| A7 | 未调试横幅 | 同 Path | ★ |

### 5.4 插件 Host 行为（参考真值）

| HostOps | `novus_path` 做法 |
|---------|------------------|
| `set_api_bp` | `DbgValFromString(mod.api)` → `bp` / `bc` + Silent + `bpcnd` |
| `resume` | `run`（仅 RECORDING） |
| 命中 | 插件 `CB_BREAKPOINT` → `wc_api_on_hit` |

---

## 6. HostOps ↔ D50 对照（防假完整）

> **结论**：D50 = Titan **直调面**；Path/API 核期望 **命令/BP 宿主面**。中间必须有 **HostOps 适配层**（I2+）。禁止写「已进入调试 ⇒ Path/API 可用」。

| 能力 | D50 现有 | Path/API 需要 | 缺口 |
|------|----------|---------------|------|
| 是否在调试 | `isDebugging()` | `is_debugging` | 可适配 |
| 继续 | `continueDebug` | `resume` / run | 可适配 |
| 日志 | `log` 信号 | `log` | 可适配 |
| 暂停 | 无公开 | `request_pause` | 要补 |
| 是否在跑 | 无公开 | `is_running` | 要补 |
| 任意命令 | **无** | `exec_direct` / `exec_async`（Trace/ticnd） | **大** |
| 符号→地址 + 软件 BP | **无** | `set_api_bp` / clear / hit 回调 | **大** |
| PE | 不需要 D50 | `wc_pe_*` | 无缺口 |

完整命令桥参考：`plugins/novus_path/wc_path_plugin.cpp` 的 `EnsureHosts`。

---

## 7. 实现分期（I0–I4）

| 刀 | 内容 | 依赖 |
|----|------|------|
| **I0** | 本文 | — |
| **I1** | W-01 PE 接壳（Qt 一屏） | 无 Host |
| **I2** | HostOps 适配层：`is_debugging` / `log` / `resume`→continue；**P1 `pauseDebug`**；`is_running` 相位表 | D50 |
| **I3** | API：**α SetBPX 直挂**（已拍）+ armed 表 + 命中泵 → `wc_api_on_hit`；**不做** β 命令 shim | I2 + 调试加厚 |
| **I4** | Path / Trace：**本阶段 parked**（见 §10）；壳灰锚指向 NovusDbg+`wcpath` | Trace 引擎缺口 |

**默认叙事**：I1 可独立；I2–I3 依赖调试加厚；**I4 不挡 I1–I3**；**不与「D50 已齐」混谈**。  
**I3 已拍**：α + R1 + V2。β 命令机禁止夹带。  
**I4 已拍**：不移植 Trace 本阶段；不把 Titan 单步 CIP 列表冒充 `.trace64` Path。

---

## 8. I2 · HostOps 适配层 API 契约（已收口 · 接码见 §15）

> 目标：在 NovusLab 内提供可传给 `wc_path_set_host` / `wc_api_set_host` 的 ops，**先接通能接的**，大缺口诚实返回失败。  
> 形：独立类型 `InspectHostBridge`，旁路持有；**不**把 ops 塞进 `DebugBackendClient` 本体。  
> **开码清单（拟改文件 / 子刀 / 验收）→ §15**（与 I1 的 §13 同级）。

### 8.1 建议表面（C++ 形 · 未写码）

```text
InspectHostBridge  (QObject / 普通 C 回调袋)
  bind(DebugBackendClient*, SessionState*)
  installPathHost() / installApiHost()   // wc_*_set_host
  uninstall()
  WC_PathHostOps pathOps() const
  WC_ApiHostOps  apiOps() const
  bool hostReady() const   // SessionState::isDebugging() && bound
```

| 回调 | I2 最小行为 | 失败时 |
|------|-------------|--------|
| `is_debugging` | `session->isDebugging()`（`DebugRunning`\|`Paused`） | 0 |
| `log` | 转发 `DebugBackendClient::log` / `session->logLine` | — |
| `resume` | `client->continueDebug()` | 0 |
| `is_running` | 见 §8.5 相位表 | 无绑定则 0 |
| `request_pause` | 见 §8.6；**已拍 P1**：I2 含 `pauseDebug()` 工人闸 | 失败 0 + hint |
| `exec_direct` | §8.7 白名单；未实现 → 0 | 0 |
| `exec_async` | 同左；`ticnd` → 未实现 | 0 |
| `open_trace_file` | `QDesktopServices::openUrl(local file)` | 降级 |
| `set_api_bp` / clear / only_main | I2：可 0；**I3=α SetBPX**（见 §9） | I2 时 0 |
| API `resume` | 同 `continueDebug` | 0 |

### 8.5 相位 ↔ `is_running` / `is_debugging`（草案）

| `SessionPhase` | `is_debugging` | `is_running` | 说明 |
|----------------|----------------|--------------|------|
| Detached / Attaching / Running / Disconnected | 0 | 0 | 仅锚定也不算调试 |
| DebugRunning | 1 | **1** | 目标在跑（未停展示） |
| Paused | 1 | **0** | 停住；Path 灌步前要的状态 |

`userdata`：建议指向 `InspectHostBridge*`，回调内读当前 `SessionState`（注意仅 UI/约定线程读相位，或原子快照）。

### 8.6 `request_pause`（**已拍 P1**）

| 档 | 行为 | 状态 |
|----|------|------|
| P0 | 恒失败 | 否决（本轮） |
| **P1** | `DebugBackendClient::pauseDebug()`：非 UI 工人闸，走 Titan 暂停路径；`InspectHostBridge::request_pause` → 调之 | **行为已拍 · 符号未写** |

与 `continueDebug` 对称；Path `wc_path_go` 在 running 时可先 pause 再 `ticnd`（ticnd 本身仍 I4）。  
失败仍须诚实（权限/未调试/闸忙）→ 0 + 底栏问题。

**债（已消 · I2.1/I2.2）**：`pauseDebug` + 工具栏暂停；`InspectHostBridge` 装/卸 HostOps；`request_pause`→pause；BP/Trace 仍恒 0。

### 8.7 `exec_*` 分派表（I2）

| 命令 | I2 | 映射 |
|------|----|------|
| `run` / `pause` | **办** | `continueDebug` / `pauseDebug`（P1） |
| `TraceSetStepFilter*` | 0 | I4 |
| `StartTraceRecording*` | 0 | I4 |
| `StopTraceRecording` | 0 | I4 |
| `ticnd*` | 0 | I4（async） |
| `bp*` / `bc*` / `bpcnd*` / `SetBreakpointSilent*` | 0 | I3 |
| 其他 | 0 | log 一次 |

### 8.2 `exec_*` 白名单（I2 可认 · 多数仍未实现）

| 命令前缀 | I2 | 备注 |
|----------|----|------|
| （空） | — | |
| `TraceSetStepFilter` / `StartTraceRecording` / `StopTraceRecording` / `ticnd` | **未实现**（I4） | 必须从宿主命令面或自研 Trace |
| `pause` / `run` | **办** | `pauseDebug` / `continueDebug`（P1） |
| `bp` / `bc` / … | **不办**（exec=0） | API 走 I3 α HostOps，不经 exec |

### 8.3 与 UI 的契约

| UI | I2 后 |
|----|-------|
| PE | 不依赖 bridge |
| Path/API 按钮 | `hostReady()` 才启用；否则横幅 |
| 点开录失败 | 底栏问题：指向 I3/I4 缺口，不假 Recording |

### 8.4 坑

| ID | 坑 | 缓解 |
|----|-----|------|
| P-W1 | 把 D50 写成已支持 Trace | 对照表 §6；exec 默认 0 |
| P-W2 | UI 线程跑 DebugLoop / 设 BP | 一律工人/闸；同 P-A6 |
| P-W3 | 仅锚定启用 Path | `hostReady` 绑 `isDebugging` |
| P-W4 | 复用 Win32 path UI 当主皮 | 已拍 Qt 自绘 |

---

## 9. I3 · α SetBPX 细则（主路已拍 · 符号/resume 待拍）

> 对照：`wc_path_plugin.cpp`（`HostSetApiBp` · `CbBreakpoint`）；Titan `SetBPX` / `DeleteBPX`。  
> **禁止** β 迷你 `DbgCmd`。

### 9.1 流程（改后）

```text
wc_api_start
  → 默认探针 set_api_bp(1) → 解析地址 → SetBPX → armed[]
  → 命中回调 → 返址/模块 → only_from_app → wc_api_on_hit → **停住（V2）**
  → 用户继续 → continueDebug
  → stop → DeleteBPX 全部 armed
```

### 9.2 符号解析（**已拍 R1**）

| 步 | 做法 | 对照插件 |
|----|------|----------|
| 1 | 调试目标：`EnumProcessModules`（或等价）按名找模块（允许无 `.dll`） | `DbgValFromString("kernel32.CreateFileW")` |
| 2 | **`GetProcAddress` → VA** | 同结果 |
| 3 | 未加载 / 无导出 | return 0 软失败 |

**否决本刀**：R2 磁盘 PE 主路；R3 双路径（加厚再开）。转发导出/WOW64：失败诚实。

### 9.3 only_from_app

| 项 | 约定 | 对照 |
|----|------|------|
| 返址 | Titan 上下文 SP → 返回地址 | `csp` + MemRead |
| from_mod | 返址模块 basename | `DbgGetModuleAt` |
| from_main | 返址基 == 主模块基；主基未知 → 有模块名则过 | `mod.main()` |
| 核侧 | `from_is_main` → `wc_api_on_hit` | 插件同 |
| `set_api_bp_only_main` | I3 no-op return 1 | 插件同 |

### 9.4 线程与命中后（**已拍 V2**）

| 规则 | 说明 |
|------|------|
| 回调 | 不重 UI；列表刷新投递 Qt 队列 |
| DebugLoop | 不占 UI 线程（P-A6） |
| **命中后** | **默认停住（Paused）**；用户点继续 → `continueDebug`。相对插件默认 `run`：**产品改口** |
| 自动续跑开关 | **不做本刀**（V3）；加厚仍可见 |

### 9.5 交付 / 不做

| 档 | 内容 |
|----|------|
| **交付** | R1 解析；SetBPX；命中进环并 **停住**；stop 清 BP；hostReady |
| **不做** | β shim · 白名单编辑 · 条件 BP · 自动 resume · Path/ticnd |

## 10. I4 · Path / Trace（**已拍 parked**）

> Path 核要的是 Novus **Trace 命令机**（`StartTraceRecording` / `ticnd` / `StopTraceRecording`…），不是 Titan `StepOver`。

| 策略 | 状态 |
|------|------|
| 本阶段 **不** vendor 移植 Trace 子系统 | **已拍** |
| 本阶段 **不** 用 CIP 单步列表冒充 W-02 / `.trace64` | **已拍** |
| NovusLab W-02 | **灰锚**：说明用 NovusDbg + 插件 `wcpath` / 路径窗；本壳按钮禁用或点开说明 |
| `exec_*` Trace 命令 | 继续 return 0 + hint「I4 parked」 |
| 将来 T1 移植 | 须 **新开磨合**（大刀）；不夹带进 I1–I3 |

### 10.1 灰锚文案（产品 · 草案）

> 「路径追踪（W-02）本阶段在 NovusLab 未接 Trace 引擎。请用 NovusDbg 插件「路径追踪(WindowCommon)」或命令 `wcpath`。PE / API 时间线仍在本壳推进。」

## 11. 仍可见未做

Path 真录制（I4 将来）· 自定义 API 白名单 · Trace 视图嵌入 · Init 进检视 · 深 Import · β 命令机 · 命中自动续跑开关

### 11.1 手测已知坑（2026-12-12）

| ID | 现象 | 根因 | 处置 |
|----|------|------|------|
| P-W5 | API 开录后点目标窗「卡死」 | 默认探针含 `SendMessageW`/`InvalidateRect`/…；每击 SoftBP + V2 闸停 DebugLoop | **已撤**高频 user32；仅留 `MessageBoxW`。命中后须点壳「继续」 |
| P-W6 | 感觉 PE 没接 | 文档 §1 仍写桩；且未「有路径自动灌」 | 文档回写；`tryLoadPeFromSession`（进 W / 锚定） |

## 12. 写码序（**已拍**）

```text
I1 PE 接壳 → I2 HostOps+pauseDebug → I3 SetBPX（α+R1+V2）
I4 Path/Trace 本阶段 parked（不挡）
```

| 刀 | 最小验收句 |
|----|------------|
| I1 | 选 exe → W 见 machine/节区/摘要；坏文件问题态 |
| I2 | 未调试横幅；调试中 hostReady；pause/continue 经桥 |
| I3 | 默认探针可中；命中列表+停住；stop 清 BP |

## 13. I1 接码清单（磨合中 · 未开码）

> 父：§3 W-01 · §12 写码序。新能力？**否**（加厚接已有 `wc_pe_*`）。

### 13.1 现况（壳 · 证据）

| 项 | 事实 |
|----|------|
| UI | `InspectModePage`：`loadPeFile`→`wc_pe_parse_file`/`format_summary`；MainWindow `QFileDialog`；无桩 |
| Path/API 钮 | 已灰；tooltip 仍泛「未接通」——I1 **可顺手**改 Path 文案为 §10.1（I4），API 仍「待 I3」 |
| CMake | `novus_engine` / `novus_scan` + **I1.1** `include(../cmake/WindowCommonLib.cmake)` → `WindowCommon_static` |
| 仓根 | `cmake/WindowCommonLib.cmake`（R-WC）建 static；根可选 SHARED/tools |

### 13.2 拟改文件（确认后写码）

| 路径 | 动作 |
|------|------|
| `NovusLab/CMakeLists.txt` | **已拍 C2**：链**整份**仓根同款 `WindowCommon_static`（`wc_pe`+`wc_path`+`wc_api` 源 + pe-parse）。`WC_BUILD_TOOLS=OFF` `WC_BUILD_SHARED=OFF`。**接法见 §13.6**（禁止莽 `add_subdirectory(..)` 撞 `project()`） |
| `InspectModePage.h/.cpp` | `bool loadPeFile(const QString& path, QString* errOut)`；去掉 stub；Path 钮→§10.1 |
| `MainWindow.cpp` | `QFileDialog` → `loadPeFile`；失败 problem；成功 log |
| （可选） | `src/inspect/PeOverview.cpp` |

**不改**：`wc_pe_backend` 算法；Debug/Scan 后端行为；本轮**不写码**（仅文档）。  
**C2 含义**：I1 虽只展示 PE，链接层一次带上 path/api **源码进静库**（符号在，Host 未接仍不能当 Path 已通）。

### 13.3 字段 → UI（首版 · 单 PlainText）

```text
wc_pe_format_summary(...)           // 优先整块
+ 可选补行：
  Machine / 64bit / EP / ImageBase / SizeOfImage
  Sections (N): sections_brief
  Import DLL count: …
```

失败：`status_string` + `last_error` → 页内 + 底栏 problem。

### 13.4 API 形（页）

| 旧 | 新 |
|----|-----|
| `setPeStubText` | **删除或**改为 `setPeText`（仅成功展示） |
| `loadPeRequested()` 无参 | 保留信号由 MainWindow 选文件 **或** 页内自带对话框（★推荐 **MainWindow 选文件** 与现结构一致） |

### 13.5 验收 / 不做

| 过 | 不过 |
|----|------|
| 选正常 exe → 非桩、可见机器类型/节区摘要 | 仍「下一步：链接 wc_pe」 |
| 坏文件/非 PE → 问题态 | 假成功 |
| Release 编过并链上整份 `WindowCommon_static`（C2） | 只改文案 |

**不做本刀**：Path 真录、API BP、会话路径自动解析、Import 详表；**不**因链了 path/api 源就宣称 W-02/03 已通。

### 13.6 C2 接法（磨合中 · 避撞 `project()`）

> 根 `CMakeLists.txt` 含 `project(WindowCommon)`；NovusLab 已是 `project(NovusLab)`。  
> **禁止**：`add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/..)` 直接吃父目录（二次 `project()` / 目标重定义）。

| 路 | 做法 | 状态 |
|----|------|------|
| **K1** | 抽 **`cmake/WindowCommonLib.cmake`**（无 `project()`） | **已拍** |
| K2 | NovusLab 双份 `add_library` | 否决作主路 |
| K3 | find_package / install | 后置 |

**已拍并落地（I1.1）**：C2 整库 + **K1** `cmake/WindowCommonLib.cmake` + R-WC1..4。终稿见 §13.7；开搞 runbook 见 §13.10。

`wc_path_ui.cpp` 链进静库可以，I1 不调用；缺 Win32 符号时补 `user32`/`shell32`/`comctl32`。

### 13.7 `cmake/WindowCommonLib.cmake` 终稿（**已落盘**）

> 根与 NovusLab 均先 `set(WC_ROOT …)` 再 `include`；`NOT TARGET` 防重复。与盘上文件一致（R-WC1：无 WC_ROOT → `FATAL_ERROR`）。

```cmake
# WindowCommonLib.cmake — no project()
if(NOT DEFINED WC_ROOT OR WC_ROOT STREQUAL "")
  message(FATAL_ERROR "WindowCommonLib.cmake: set WC_ROOT before include (R-WC1)")
endif()
set(WC_LIB_SOURCES
  "${WC_ROOT}/src/wc_pe_backend.cpp"
  "${WC_ROOT}/src/wc_path_session.cpp"
  "${WC_ROOT}/src/wc_path_ui.cpp"
  "${WC_ROOT}/src/wc_api_session.cpp")
set(WC_PUBLIC_INCLUDE "${WC_ROOT}/include")
# pe-parse → ${CMAKE_BINARY_DIR}/wc_peparse；WindowCommon_static ← ${WC_LIB_SOURCES}
# Win32: user32 shell32（缺符再补 comctl32）
```

**根**：`set(WC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})` + `include`；SHARED 用 `${WC_LIB_SOURCES}`；保留 tools/install。  
**NovusLab**：`set(WC_ROOT …/..)` + `WC_BUILD_SHARED OFF` + `include` + `target_link_libraries(NovusLab PRIVATE WindowCommon_static)`。

### 13.8 WC_ROOT / SHARED（**已拍 · I1.1 已落地**）

| ID | 约定 |
|----|------|
| R-WC1 | `WindowCommonLib.cmake`：**要求**调用方先设 `WC_ROOT`；未设 → `FATAL_ERROR`（不猜路径） |
| R-WC2 | 根：`set(WC_ROOT ${CMAKE_CURRENT_SOURCE_DIR})` 后 `include(cmake/WindowCommonLib.cmake)` |
| R-WC3 | NovusLab：`set(WC_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)` 后同 `include` |
| R-WC4 | lib.cmake `set(WC_LIB_SOURCES …)`；根 SHARED 用 **`${WC_LIB_SOURCES}`** |

### 13.9 I1 开码子刀序（**已拍**）

> 父：§13.2–13.8。**禁止**先 UI 后 CMake 假完整。

| 子刀 | 内容 | 验收句 | 状态 |
|------|------|--------|------|
| **I1.1** | lib.cmake + 根/Lab include + 双树 Release | 根：`WindowCommon_static`+`WindowCommon`+`wc_peinfo`；Lab：`NovusLab` 链 static | **done** |
| **I1.2** | `InspectModePage` 真 `wc_pe_*`；MainWindow 选文件 | 非桩摘要；坏文件问题态 | **done** |
| **I1.3** | Path tooltip→§10.1；API 仍「待 I3」 | 灰锚诚实 | **done** |

**不做本包**：Import 详表、会话路径自动解析、HostOps、手测强制。

### 13.10 I1.1 开搞 + 双树验收 runbook（**已拍**）

```text
1) 删仓根误文件 cmake / windeployqt（若仍在）；确保 cmake/ 为目录
2) 落盘 cmake/WindowCommonLib.cmake；改根与 NovusLab CMakeLists；回写 §13.7
3) 各 build 树：删 CMakeCache.txt + CMakeFiles/（保留目录）
4) 根（先）：
   cmake -S <WC_ROOT> -B <WC_ROOT>/build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build <WC_ROOT>/build --target WindowCommon_static WindowCommon wc_peinfo
5) Lab（后；`project` 须含 **C**，因 pe-parse）：
   cmake -S <WC_ROOT>/NovusLab -B <WC_ROOT>/NovusLab/build -G Ninja
     -DCMAKE_BUILD_TYPE=Release
     -DCMAKE_PREFIX_PATH=<WC_ROOT>/.tooling/Qt/6.8.3/msvc2022_64
   cmake --build <WC_ROOT>/NovusLab/build --target NovusLab
6) 双绿 → I1.1 done；缺 Win32 符 → 补 comctl32 后重跑同清单
7) 若 Titan 缺 `TitanEngine/ntdll_x64.lib`：从 WinSDK `…\um\x64\ntdll.lib` 拷入同名路径后再编 Lab（vendor 缺口，非 WC 源表问题）
```

---

## 14. 待办方向

| 顺序 | 项 |
|------|-----|
| 0 | I1–I3 done；**P-W5/P-W6 已补**（撤 user32 风暴 + PE 自动灌 + 文档） |
| 1 | D51–D58 + D16 **手测 OK**；下一刀按账本（写断/DLL/符号/W…） |
| — | I4 Path/Trace **parked**；API 手测请重编后再验 |
| 并行 | 仅文档可与 I1 码并行；**禁止** I1/I2 产品码双轨 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 写码序 I1→I2→I3；C2；K1；Lib.cmake 草稿 |
| 2026-12-12 | R-WC1..4：强制 WC_ROOT；SHARED 复用 WC_LIB_SOURCES；开码仍延后 |
| 2026-12-12 | I1 子刀 I1.1→1.3；I2 升 §15 接码清单；码串行、文档可并行；仍未开码 |
| 2026-12-12 | **开搞 I1.1**：落盘 lib.cmake；根/Lab CMake；§13.7 终稿 + §13.10 runbook；双树清缓存编验 |
| 2026-12-12 | I1.1 **验收过**：根三目标绿；Lab `NovusLab.exe` 链 `WindowCommon_static` 绿；Lab `project(… CXX C)`（pe-parse）；缺位 `ntdll_x64.lib` 用 WinSDK x64 `ntdll.lib` 拷入 Titan 目录后编通 |
| 2026-12-12 | **I1.2**：`loadPeFile`+`QFileDialog`；去桩；失败→底栏 problem；成功→summary |
| 2026-12-12 | **I1.3**：Path tooltip + 点击说明 → §10.1；API tooltip 仍待 I3 |
| 2026-12-12 | **I2.1**：`pauseDebug` + `ThreaderPauseProcess` 软暂停；工具栏暂停仅 DebugRunning；继续走 Resume 或首停闸 |
| 2026-12-12 | **I2.2**：`InspectHostBridge`；debugStarted install / ended uninstall；exec run/pause；API BP 恒 0 |
| 2026-12-12 | **I2.3**：W hostReady 横幅；Path/API 钮态；点 Path→`wc_path_start_and_go` 诚实失败；API→`wc_api_start` 待 I3 |
| 2026-12-12 | **I3**：R1 远程基+本地 RVA；`SetBPX` SoftBP；命中 `wc_api_on_hit` 后闸停（V2）；核侧接受命中不再自动 resume；插件改自行 `run` |
| 2026-12-12 | 手测：P-W5 撤默认 user32 高频探针；P-W6 PE 自动灌 + §1 回写；下一刀意向 D51 NextScan |

---

## 15. I2 接码清单（与 §13 同级 · I2.1/I2.2 已落地）

> 父：§8 契约 · §7 I2 · §12 验收句。非 Trace/非 SetBPX。

### 15.1 现况（壳 · 证据）

| 项 | 事实 |
|----|------|
| HostOps | **有** `InspectHostBridge`；调试起 `wc_*_set_host`，结束 uninstall |
| 暂停 | **有** `pauseDebug`（`ThreaderPauseProcess`）；工具栏 DebugRunning 可点 |
| 继续 | `continueDebug` / 软暂停 Resume |
| 相位 | `isDebugging` / `DebugRunning` / `Paused` 供 HostOps |
| W UI | 横幅 + Path/API 随 `hostReady`；就绪点击诚实失败（I4/I3） |
| 参考 | `plugins/novus_path/wc_path_plugin.cpp` · `EnsureHosts()` |

### 15.2 拟改文件（确认后写码）

| 路径 | 动作 |
|------|------|
| `NovusLab/src/backend/DebugBackendClient.h/.cpp` | 增 `pauseDebug()`；`GateAction` 增 `Pause`（或等价 Titan 暂停路径）；成功后会话 → `Paused`（经现有信号/槽，忌 UI 线程进 DebugLoop） |
| `NovusLab/src/inspect/InspectHostBridge.h/.cpp` | **新建**：`bind` / `installPathHost` / `installApiHost` / `uninstall` / `hostReady`；实现 §8.1 表（I2 必办 + 恒 0） |
| `NovusLab/src/MainWindow.cpp`（及 .h 若需） | 持有/生命周期 Bridge；`enterDebug`/`debugEnded` 时 install/uninstall；接线 `actPause_` → `pauseDebug`；W 页 `hostReady` 横幅 |
| `NovusLab/src/InspectModePage.*` | Path/API 启用条件改 `hostReady()`；未就绪横幅（§8.3）；**不**在此实现 BP/Trace |
| `NovusLab/CMakeLists.txt` | 把 Bridge 源加入目标（I1.1 之后已有 `WindowCommon_static`） |

**不改**：`wc_pe` 展示逻辑（I1）；`wc_path`/`wc_api` 核算法；Titan 外进程终态；I3 `SetBPX`；I4 Trace 命令（exec 保持 0）。

### 15.3 回调交付矩阵（I2）

| 回调 | I2 交付 | 备注 |
|------|---------|------|
| `is_debugging` / `is_running` / `log` / `resume` / `request_pause` | **必办** | pause→`pauseDebug`；相位 §8.5 |
| `exec_direct` / `exec_async`：`run`/`pause` | **必办** | 其余前缀 **0** + 可 log 一次 |
| `open_trace_file` | 可办（本地打开）或降级 0 | 不假装 Recording |
| `set_api_bp` / clear / only_main | **恒 0** | I3 |
| Trace / `ticnd` / `bp*` | **恒 0** | I4 / I3 |

### 15.4 I2 开码子刀序

| 子刀 | 内容 | 验收句 |
|------|------|--------|
| **I2.1** | `pauseDebug`：闸上已停则诚实返回；DebugRunning→`ThreaderPauseProcess`+快照；继续可 Resume | 点暂停→`Paused`；失败 log | **done** |
| **I2.2** | `InspectHostBridge` bind + path/api `set_host`；调试起装/结束卸；`hostReady`⇔调试中且已装 | 未调试 0；调试中 1；结束 uninstall | **done** |
| **I2.3** | W：横幅 + Path/API 随 `hostReady`；就绪后点 Path/API 诚实失败（I4/I3） | 未调试黄幅；调试中绿幅；不假 Recording | **done** |

### 15.5 验收 / 不做

| 过 | 不过 |
|----|------|
| §12 I2 句：未调试横幅；调试中 hostReady；pause/continue 经桥 | 仅锚定即 hostReady |
| `pauseDebug` 符号存在且工人闸，非 UI 空槽 | 只有按钮无 Titan/闸 |
| I2 恒 0 的 BP/Trace 不伪装成功 | 空表「正在录」 |

**不做本包**：α SetBPX（I3）；Path 真录 / `ticnd`（I4）；Win32 `wc_path_ui_show` 当主皮；与 I1 **产品码**并行开工（除非账本显式改口）。

### 15.6 与 I1 / 文档并行

| 轨 | 规则 |
|----|------|
| 文档 | §8/§15 可与 I1 实现同步改 |
| 产品码 | **串行** I1.1→I1.3 →（默认）I2.1→I2.3 |
| 改口 | 「先开 I2.1」须写入 product-decision 或本校准表 |
