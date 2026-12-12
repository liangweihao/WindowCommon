# NovusLab · 换假桩接线（D49 / 60A）

> **本刀**：`ScanWorkerClient` 接 `novus_scan`；真 hits + cancel。  
> **不做**：NextScan · 地址表改冻 · L-调试接壳 · 外进程 · mid-scan 进度条（加厚）  
> 父：D47 · D48 · D46（H1+E1）  
> 对照：G2 `firstscan`/`TerminateScan` · [line-L-scan.md](line-L-scan.md) · [backend-v0](../NovusLab/protocols/backend-v0.md)

## 1. 现况（壳 · 证据）

| ID | 用户可见 | 代码事实 |
|----|----------|----------|
| S1 | 点「开始扫描（worker 桩）」→ ~1.2s 后固定 3 行假地址 | `ScanWorkerClient::startExactScanStub` + `QTimer` |
| S2 | 结果与目标内存无关 | 硬编码 `0x7FF6…` |
| S3 | 无取消入口；`cancelStub` 无 UI 接线 | `ScanModePage` 仅 `startScanRequested` |
| S4 | 扫核已绿，壳 exe **未**链 `novus_scan` | CMake 只 `add_subdirectory`，未 `target_link_libraries(NovusLab … novus_scan)` |
| S5 | 切 A 时假扫仍跑完（D16 预演） | Timer 不随 Tab 停 |

## 2. 流程说明（改后）

```text
已锚定 → MainWindow 取 session_->pid()
  → 解析精确值（十进制 / 0x 十六进制 → dword）
  → ScanWorkerClient::startExactScan(pid, value)
       → 非 UI 工人线程：ExactDwordScanner.scan({pid,value})  （H1 自开柄）
       → 完成/失败/取消 → queued 回 UI → 结果列表真地址行
  → 扫中：按钮变「取消扫描」→ cancel() → requestCancel()
  → 切 A：工人继续；底栏「扫描进行中」（D16；勿因切页 cancel）
```

## 3. 接线契约（待执行 · 61A）

| 点 | 约定 | 取自 / 依据 |
|----|------|-------------|
| API | `startExactScan(quint32 pid, const QString& valueText)` / `cancel()`；删或私有化 stub 路径 | D47 · backend-v0 `scanExact`/`cancel` |
| pid | **仅**会话 `SessionState::pid()`；扫核自开柄（H1） | D46 · ProcessHandler 语义 |
| 值解析 | 空/非法 → `scanFailed`；`0x` 前缀十六进制 | D47 vtDword |
| hits 行 | `0x%016llX  = %u`（地址 + 扫的值） | 现桩可读性 |
| 线程 | `std::thread` + `QMetaObject::invokeMethod(..., Qt::QueuedConnection)`；**禁止** UI 线程扫；**不**引 QtConcurrent（CMake 现仅 Widgets） | D40 镜像过渡 |
| cancel UX | 扫中 **同一按钮** 文案「取消扫描」→ `cancel()`；无第二按钮 | TerminateScan 本刀最小 |
| progress | 本刀：开始/结束日志 + 终态 hits；**不**做 mid-scan 信号（扫核无回调钩） | 加厚后刀 |
| CMake | `NovusLab` **PUBLIC/PRIVATE link** `novus_scan` + include | S4 |
| 文案 | 按钮去掉「桩」；日志写 `novus_scan` / 真 hit 数 | P-B2 |
| 切 A | 不调 cancel；busy 时底栏任务态保持 | D16 |

## 4. 验收

| 过 | 不过 |
|----|------|
| 附加真实进程后扫已知 dword → 真地址或诚实 0 + 日志 | 仍出固定假三行 |
| OpenProcess 失败 → `scanFailed` 明文，不崩 | 空成功 |
| 扫中切 A，扫未无故停 | 切页即 cancel |
| 取消长扫能停（或很快结束且日志 cancelled） | cancel 无效 |
| 未附加仍禁扫（D18） | — |
| Release 壳编过且链上 `novus_scan` | 只改文案仍链不上 |

## 5. 本刀不做（仍可见）

NextScan · 地址表改冻 · mid-scan 进度条 · 外进程 worker · L-调试 Titan 接壳（D41）· D28 传输

## 6. 待办

| 顺序 | 项 |
|------|-----|
| 0 | 本文 + D49 |
| 1 | **执行**接线（61A）→ **已落地** |
| 2 | **手测** → **OK**（能扫到 · 2026-12-12） |
| — | 加厚：NextScan / 表 / progress 回调（另刀） |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 60A/D49：换假桩契约；待执行 61A |
| 2026-12-12 | 61A：ScanWorkerClient ↔ novus_scan；CMake link；取消同钮 |
| 2026-12-12 | 手测 OK：能扫到；D49 → done |
