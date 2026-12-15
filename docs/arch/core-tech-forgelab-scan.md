# ForgeLab → NovusLab · 扫描/表核心思路（G2）

> 服务 NovusLab（D8/D9/D21/D29）· 非 CE 全书  
> 结构：现况 · 核心思路（保真）· NovusLab 切开 · 待办方向（D30）  
> 索引：[core-tech-doc-index.md](core-tech-doc-index.md) · 复用边界：[core-tech-reuse-boundary.md](core-tech-reuse-boundary.md)（G3）  
> 分层地图旁证：MyAgents `skills/cheat-engine/repo-map.md`（CE 血统；ForgeLab 对应 `ForgeLab/*.pas`）

## 1. 现况

| 项 | 事实 |
|----|------|
| 宿主仓 | `D:\code\ForgeLab` |
| 扫描主场 | `ForgeLab/memscan.pas` — `TMemScan` / `TScanController` / `TScanner` |
| 类型枚举 | `ForgeLab/commontypedefs.pas` — `TScanOption` / `TVariableType` |
| 地址表 | `addresslist.pas` — `TAddresslist`；编辑 `addresslisteditor.pas` |
| 进程/内存访问 | `ProcessHandlerUnit.pas` · `NewKernelHandler.pas`（**M0 默认不依赖 DBK 开箱**） |
| 符号 | `symbolhandler.pas` |
| 品牌/驱动 | `OWN-BRAND.md`；换机 `docs/cross-machine-portability.md` |
| 与 WC | `docs/WindowCommon.md` |
| **NovusLab** | 扫描 Tab 有 UI + **假结果异步桩**；无外进程 worker；真扫排在 D23 **最后一刀** |

## 2. 核心思路（保真）

### 2.1 扫描不是「一次 ReadProcessMemory」

`memscan.pas` 把扫描建成对象：

| 概念 | 作用（从类型/注释可读） |
|------|------------------------|
| `TMemScan` | 扫描控制对象 |
| `TScanController` / `TScanner` | 控制与工作线程侧 |
| `TMemScanGuiUpdateRoutine` | 进度：`total` / `currentlyscanned` / `foundcount` → GUI |
| `TCheckRoutine` / `TStoreResultRoutine` | 比较新旧值、存结果 |
| `TPostScanState` | 扫后优化/存盘/收尾等阶段 |

→ 对 NovusLab：**进度与 hits 必须可异步推送**（对齐 D16：切走 A 扫描仍继续）。

#### 2.1′ 对外 API（真扫前必读）

锚：`TMemScan`（`memscan.pas` ≈750–753）

| 方法 | 作用 |
|------|------|
| `firstscan(_scanOption, _VariableType, _roundingtype, _scanvalue1, _scanvalue2, _startaddress, _stopaddress, _hexadecimal, _binaryStringAsDecimal, _unicode, _casesensitive, _fastscanmethod=…, _fastscanparameter=…, _customtype=…)` | 首轮扫 |
| `NextScan(_scanOption, _roundingtype, _scanvalue1, _scanvalue2, _hexadecimal, _binaryStringAsDecimal, _unicode, _casesensitive, _percentage, _compareToSavedScan, _savedscanname)` | 再过滤 |
| `TerminateScan(forceTermination: boolean)`（≈748） | 取消/强制停扫 |

枚举（`commontypedefs.pas`）：

| 类型 | M0 相关值 |
|------|-----------|
| `TScanOption` | **`soExactValue = 1`**（另有 Unknown/Between/Changed… — M0 不做全集） |
| `TVariableType` | **`vtDword = 2`**（另有 Byte/Word/Qword/Float…）；地址表默认手工加项也常用 `vtDword`（`addresslist.pas`） |

**M0 精确值一例（产品口径，非抄宿主 UI）：**

```text
firstscan(
  soExactValue,   // 精确值
  vtDword,        // 4 字节
  rtRounded,      // 舍入类型：与宿主调用点一致即可；worker 可固定一种
  "<用户输入的十进制或十六进制字符串>",  // _scanvalue1
  "",             // _scanvalue2 精确值不用
  start, stop,    // 地址范围：可先全用户态默认范围
  hex?, false, false, false,
  fsmNotAligned
)
```

宿主旁证：`FindWindowUnit.pas` / `MainUnit` 等对 `firstscan(soExactValue, …)` 的调用。

#### 2.1″ 取消

- `TerminateScan(forceTermination)`：停扫；强制终止后宿主提示后续扫可能异常（字符串资源 ≈869）——NovusLab worker 应用等价 cancel，必要时要求「重新开扫」而不是静默坏状态。

### 2.2 结果 → 地址表（用户闭环）

| 步骤 | 宿主概念 | 能力账本 |
|------|----------|----------|
| 出 hits | memscan 结果集 + `foundcount` / GUI 更新例程 | F-03 / F-04 |
| 加入表 | `TAddresslist` / `addAddressManually` | F-05 |
| 激活/冻结 | `ActivateSelected` / FreezeType | F-06 |
| 再过滤 | `NextScan` | F-04 |

M0 最小：精确值一类 → 列表 → 至少一项进表 → 改值或锁定。

#### 2.2′ hits 如何进 NovusLab（保真边界）

| 层 | 事实 / 约定 |
|----|-------------|
| 宿主 | 多线程扫 → 存结果 → GUI 例程刷 `foundcount`；结果落盘格式本文**不展开**（避免假装已逆向完） |
| NovusLab worker | 须能异步推 `progress` / `hits[]` / `done`；切 A 时不停（D16） |
| 壳 | 结果表消费 hits；「加入地址表」走自有表模型（可先薄实现） |

### 2.3 分层（对照 repo-map，FL 目录同构）

```text
UI / 地址表（addresslist）
    ↑
memscan（扫） + symbolhandler
    ↑
ProcessHandler / NewKernelHandler（读内存；可选内核）
```

反汇/汇编在 FL 也有，但 **NovusLab 产品默认：反汇主场归 A（Novus）**，B 不另立第二套真理（见能力账本冲突默认 · G3）。

### 2.4 明确后置（勿当 M0 核心）

指针扫、AA、深 Lua、DBK/FLVM、ceserver 远程、结果文件格式全书 — 账本「后」。

### 2.5 句柄与共用会话（F-01）

锚：`ProcessHandlerUnit.pas`

| 概念 | 符号 |
|------|------|
| 进程对象 | `TProcessHandler` / 全局 `processhandler` |
| PID | `processid: dword` |
| 句柄 | `processhandle: THandle` |

| 规则 | 说明 |
|------|------|
| **一个产品会话一个 pid** | 与 A 附加同一目标（F-01 / N-01）；禁止 A/B 各开各的互不理 |
| 谁打开柄 | **D46**：扫 worker **自开**读柄（仅用会话 pid）；调试后端自持 Titan 调试会话；两柄分离；**不要**壳 UI 线程 DebugLoop |
| DBK | `NewKernelHandler` / 驱动能力后置；默认用户态读 |

## 3. NovusLab 切开

| 放哪 | 内容 |
|------|------|
| **壳（Qt）** | 扫描模式布局、条件输入、结果/表 UI、任务态「扫描中」、D16 切走不藏任务 |
| **扫描 worker（外进程 · D21）** | `scanExact` / `progress` / `hits` / `done` / `cancel`（`backend-v0.md`） |
| **可复用** | 优先：抽 memscan 逻辑或等价读内存扫描进 worker；不是嵌 ForgeLab 主窗 |
| **禁止** | HWND 嵌 FL；在壳里重写完整 CE；让 B 反汇与 A 抢主场 |

```text
NovusLab 壳  --(协议, D28 未定)-->  Scan worker  --读目标内存-->  hits
     ^ 结果表 / 地址表；切 A 时 worker 仍跑（D16）
```

**复用边界**：总表见 [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md)（G3）。

### 3′ 协议消息 ↔ 符号

| `backend-v0` | ForgeLab 锚 |
|--------------|-------------|
| `scanExact { pid, value, type }` | `firstscan(soExactValue, vtDword|…, value, …)`；`pid`→与会话一致 |
| `progress` | GUI 更新例程的 total/scanned/foundcount 思路 |
| `hits[]` | 结果集对外投影（格式自定，须稳定） |
| `done` | 扫正常结束 / post-scan 可汇报 |
| `cancel` | `TerminateScan` |

## 4. 待办方向

| 顺序 | 项 | 账本 |
|------|-----|------|
| 0 | G2 加厚 + G3 | D32 |
| 1 | 首扫 dword **D49 手测 OK**（同进程工人；非外进程终态） | D47–D49 |
| 2 | NextScan **D51 手测 OK** | F-04 |
| 3 | 地址表改冻 **D52 手测 OK** | F-05/F-06 |
| 4 | 外进程 scan worker（D21）待 D28 | D28 |
| — | 指针扫 / Lua / 驱动 / 结果文件格式全书 | 后 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 初版：四块；锚 memscan/addresslist/ProcessHandler |
| 2026-12-12 | 33A 加厚：FirstScan/NextScan/TerminateScan、M0 精确值例、句柄共用、协议锚；G3 交叉引用 |
