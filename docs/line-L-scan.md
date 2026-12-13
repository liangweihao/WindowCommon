# L-扫描表 · 对齐 ForgeLab（能力线展开 · 55C）

> **线**：差异线（主参考 ForgeLab）；与 L-调试并列挂在 **L-会话** 上（D38）。  
> **方法**：按阶段加厚对齐参考（D37），禁止「最小假扫」冒充实齐；须含 **流程说明**。  
> 父：[novuslab-capability-lines.md](novuslab-capability-lines.md) · G2 · 会话契约 · 能力账本 B  
> **现况**：壳 B 首扫/再次/地址表手测 OK（D49/D51/D52）；D48 冒烟已过；D50 调试已接；无外进程 worker（D40 过渡）。

## 1. 现况

| 项 | 事实 |
|----|------|
| NovusLab | `ScanModePage` + `ScanWorkerClient` 工人线程调 `novus_scan`；首扫 dword 真 hits + cancel（D49 手测 OK） |
| 会话 | 与 A 共用 D33 锚定 pid；未附加进 B → 横幅先附加（D18） |
| 宿主仓 | `D:\code\ForgeLab` · `ForgeLab/memscan.pas` 等 |
| 协议 | `backend-v0` 有 `scanExact` / `cancel` / `progress`/`hits`/`done` 草稿 |
| 引擎 | **D46=E1**：C++ `ExactDwordScanner`（firstscan + `nextExact`）；写/冻 API 随 D52；**D51 手测 OK** |
| 与 L-调试 | D16：扫中切 A → 扫继续 + 底栏任务态；反汇主场仍在 A（F-09）；D50 调试手测已过 |

## 2. 参考地图（须写清结构 · D35）

| 层 | 路径 / 符号 | 职责 |
|----|-------------|------|
| 扫描对象 | `memscan.pas`：`TMemScan` | 首扫/再扫/取消总控 |
| 首扫 | `TMemScan.firstscan(soExactValue, vtDword, …)`（≈750+） | 精确值等；类型见 `commontypedefs.pas` |
| 再过滤 | `NextScan(...)` | 在上次 hits 上收敛 |
| 取消 | `TerminateScan(forceTermination)`（≈748） | 强制后可能需重开扫 |
| 进度 GUI | `TMemScanGuiUpdateRoutine`：`total` / `currentlyscanned` / `foundcount` | 异步刷进度 |
| 进程 | `ProcessHandlerUnit`：`processid` / `processhandle` | 与会话同一 pid（F-01） |
| 地址表 | `addresslist.pas`：`TAddresslist` · 激活/冻结 | 改值落点（F-05/F-06） |
| 内存访问 | `NewKernelHandler` 等；**M0 默认不依赖 DBK 开箱** | 用户态读优先 |
| 非主场 | FL 反汇 / DebuggerInterface | **跳 A**；禁止第二调试真理 |

## 3. 流程说明（改后 · 强制）

### 3.1 主路径（精确值 → 表）

```text
L-会话已有 pid（仅锚定或已调试均可；D46=H1 自开柄）
  → B 模式：vtDword + 精确值
  → 工人线程 firstscan 语义（D47）→ 异步 progress / hits（换假桩）
  → （加厚）NextScan → 进表 → 改值/冻结
  → 取消：Terminate 语义；切 A：扫继续 + 底栏任务态（D16）
```

### 3.2 关键分叉

| 分叉 | 改后行为 |
|------|----------|
| 无目标 | 横幅先附加（D18）；不假扫 |
| 权限不足 | 问题态；不装「0 hits 成功」 |
| 强制 Terminate 后 | 提示可能需重开扫；禁止静默坏状态 |
| 目标脱离/死亡 | cancel + 失效信号（叠 P-A2） |
| 切到 A | 扫继续；底栏可见（D16） |
| 想看反汇 | 跳 L-调试；B 不立第二套 CPU |

## 4. 本线交付 / 加厚排期 / 仍可见

### 4.1 本线要对齐的逻辑链（可多刀）

| 序 | 对齐项 | 账本 | 宿主锚 |
|----|--------|------|--------|
| 1 | 同一 pid 上真扫（精确值 dword 先） | F-03 | `firstscan(soExactValue, vtDword, …)` |
| 2 | 进度 + hits 异步 | F-03/04 | GuiUpdateRoutine |
| 3 | NextScan 再过滤 | F-04 | `NextScan` |
| 4 | 加入地址表 | F-05 | `TAddresslist` |
| 5 | 改值 / 冻结 | F-06 | Activate / Freeze |
| 6 | 取消诚实 | — | `TerminateScan` |
| 7 | 切 A 扫继续 | D16 | 任务态 |

### 4.2 文档展开本轮（55C）交付

| 档 | 内容 |
|----|------|
| **本轮交付（文档 55C）** | 参考地图、流程、交付序、冲突、坑 |
| **开扫第一刀（D47）** | 精确值 **vtDword**；工人线程；H1 自开柄；C++ firstscan 语义；**真 hits 换假桩**；cancel；progress |
| **本刀加厚（近）** | NextScan；进地址表；改值/冻结；类型 UI 加厚；迁外进程（D21） |
| **仍可见未做** | 多级指针 F-07 · AOB 深模式（D69 薄 AOB 已手测）· 未知/增减深模式（D70 开搞）· AA/Lua/DBK · .CT… |

### 4.3 禁止

- 「假结果桩」当终态真扫  
- 与 L-调试双轨抢同一迭代的实现带宽（文档可并集）  
- 在 B 做第二套反汇真理  

## 5. 冲突与优劣（本线相关）

| 点 | FL | Novus | 结论 |
|----|-----|-------|------|
| memscan 主场 | 有 | 无 | **用 FL 线** |
| 反汇 | 亦有 | CPU 主场 | **跳 A**（已拍） |
| 改值 | 地址表 | patch 后 | 表→本线；patch→L-调试后 |
| 句柄 | `processhandle` | TitanOpenProcess | **D46 = H1**（见 §5.1） |
| 引擎进 WC | Pascal `memscan.pas` | C++ Titan 可 CMake 拷 | **D46 = E1**；不能照搬 D42 拷 `.pas`（见 §5.2） |

### 5.1 P-B1 句柄（**D46 已拍 = H1**）

| 证据 | 含义 |
|------|------|
| FL `ProcessHandlerUnit`：`processid` + `processhandle`；`setProcessHandle` 可换柄 | 扫侧持**读内存柄**，与「是否在调试」可分离 |
| G2：一个产品会话一个 **pid**；worker 读该 pid；调试后端另持调试会话 | **pid 唯一**；柄可以不止一把 |
| Novus：`TitanOpenProcess` / DebugLoop | 调试柄不宜当扫的唯一读通道 |
| D33 锚定 | 现只有 pid；扫码时 worker **自开**柄 |

**已拍（H1）**：扫 worker 用会话 **pid** **自开** `OpenProcess`（读/写所需）；与 Titan 调试柄**分离**；仅锚定也可扫。  
**否**：H2（必须先调试才能扫）；H3（壳一把柄扫/调试硬共用）。

### 5.2 扫引擎落点（**D46 已拍 = E1**）

| 证据 | 含义 |
|------|------|
| FL 扫描主场是 **Pascal**（`memscan.pas`） | **不能**像 D42 一样整树丢进 NovusLab MSVC CMake |
| D42 精神 | 隔离试验、少改原仓；bug 回馈 |
| D21 / D40 | 终态外进程；允许同进程工人线程过渡 |

**已拍（E1）**：语义对齐 `firstscan` / `NextScan` / `TerminateScan`；实现为 WC 内 **C++** 扫核 + worker（可先同进程工人线程，镜像 D40）；**不**把 `.pas` 链进 Qt；不改 ForgeLab 主树做试验。  
**Parked**：E2 Delphi worker；**倾向否** E3 外指改 FL 主树。

## 6. 坑（本线必读）

| ID | 坑 | 缓解 |
|----|-----|------|
| P-B1 | 扫与调试句柄权限不同 | **D46=H1**：扫自开读柄；与 Titan 分离 |
| P-B2 | 假扫桩被当成真扫 | UI/日志标明；M0 验收句对着 firstscan |
| P-B3 | Terminate 后半残状态 | 强制取消后要求重开扫 |
| P-B4 | 切 A 误停扫 | 守 D16 |
| P-B5 | 把 D42「CMake 拷 C++」误套到 Pascal FL | **D46=E1**；禁止假装 `.pas` 已进 NovusLab 工程 |
| P-B6 | 未拍落点就改 ForgeLab 主树 | **D46**：隔离；E3 parked/倾向否 |

## 7. 待办方向

| 顺序 | 项 |
|------|-----|
| 0 | 本文落盘（55C） |
| 1 | P-B1 + 引擎落点 → **D46 已拍** |
| 2 | 开扫第一刀范围 → **D47 已拍** |
| 3 | D48 扫核+冒烟 → **已过**（[scan-core-smoke.md](scan-core-smoke.md)） |
| 4 | D49 换假桩 → **手测 OK**（[scan-stub-replace.md](scan-stub-replace.md)） |
| 5 | D50 调试接壳 → **手测 OK** |
| 6 | D51 NextScan → **手测 OK** |
| 7 | D52 地址表（76A）→ **手测 OK** |
| — | 禁与调试加厚双轨抢同一迭代实现带宽 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 55C：L-扫描表展开；非开扫码；标明 D41 接壳仍欠 |
| 2026-12-12 | 56A：§5.1/5.2 证据+候选；Pascal≠D42 拷贝 |
| 2026-12-12 | 56A-1/D46：H1+E1 已拍 |
| 2026-12-12 | 57A/D47：第一刀精确值+工人+换假桩+cancel |
| 2026-12-12 | 58A/D48：先扫核编通；不接 B UI |
| 2026-12-12 | 60A/D49：换假桩接线契约 |
| 2026-12-12 | 61A：ScanWorkerClient 真扫 + 取消同钮；编过 |
| 2026-12-12 | D49 手测 OK（能扫到）；下一刀磨 NextScan |
| 2026-12-12 | 66A/D51：NextScan 范围已拍；磨开搞分刀 |
| 2026-12-12 | 68B：核+壳同刀；磨开搞细则 ★69A |
| 2026-12-12 | 69A 已拍；磨会话清 hits + 开搞闸 |
| 2026-12-12 | 70A 边界已拍；磨执行序/手测勾选 |
| 2026-12-12 | 71A 收口；待明示开搞写码 |
| 2026-12-12 | D24 回写：现况对齐 D49/D50；D51/D52 待办 |
| 2026-12-12 | 72B：D51 执行挂起；磨表 vs 调试分叉 |
| 2026-12-12 | 73A/D52：磨地址表；待 ★74A 范围 |
| 2026-12-12 | 74B：加入+改值+冻结同刀；磨 ★75A |
| 2026-12-12 | 75A+75B 合成；磨 ★76A 先核后壳序 |
| 2026-12-12 | 76A 执行：write/freeze + AddressTable 壳；smoke OK |
| 2026-12-12 | D51 解封开搞：`nextExact` + Worker/壳/smoke OK；待手测 |
| 2026-12-12 | D51 手测 OK（再次扫描） |
| 2026-12-12 | D52 手测 OK（加入→改值→冻结→脱离） |
