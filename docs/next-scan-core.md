# NovusLab · NextScan（D51 / 68B / 69A）

> **范围（66A）**：精确值 vtDword；上次 hits 上再读收敛；cancel。  
> **开搞分刀（68B）**：核 + 壳同刀。  
> **细则（69A）**：Worker 持 `vector<uint64>`；壳独立「再次扫描」；「开始扫描」= first+清空；核 `nextExact` + smoke。  
> **不做**：表改冻 · 其它扫选项 · mid-scan 进度 · 外进程 · 调试加厚 · foundlist 文件 · 从 QList 文案反解析地址  
> 父：D47 · D49 · F-04 · G2 · FL `TMemScan.NextScan`

## 1. 现况

| ID | 事实 |
|----|------|
| S1 | `ExactDwordScanner::scan` 全图首扫；壳 D49 已接 |
| S2 | **已有** `nextExact`；Worker 持 `lastHits_` |
| S3 | 「开始扫描」+「再次扫描」+取消 |
| S4 | MainWindow：`onStartScan` / `onNextScan`；脱离/重附 `clearHits` |

## 2. 已拍流程（69A）

```text
开始扫描 → firstscan → Worker 存 hits[] + 列表；启用「再次扫描」
再次扫描 → nextExact(pid, valueEdit, previous hits) → 覆盖 hits[] + 列表
开始扫描（再点）→ 清空 hits → 全图 first（不与再次混淆）
无 hits → 「再次」禁用
扫中 → 主路径仍可用取消；切 A 不 cancel（D16）
禁止 next 默默全图重扫
```

## 3. 会话边界（**70A 已拍**）

| 事件 | 约定 |
|------|------|
| 脱离 / `resetToEmpty` / 换 pid 重附 | **清** hits + 禁再次 + 清空结果列表 |
| 仅切 A/B Tab | **不清** hits（D16） |
| 调试进入/脱离 | **本刀不清**扫 hits（H1≠Titan；加厚另磨） |

## 4. 开搞细则状态

| 项 | 状态 |
|----|------|
| ★69A Worker 持地址 + 独立再次钮 | **已拍** |
| 69B 主钮变文案 | 否 |
| 69C 列表抠地址 | 否 |

## 5. API / 接线草图（执行时）

| 层 | 约定 |
|----|------|
| 核 | `ExactDwordScanner::nextExact(pid, value, previousAddrs)` → `ExactDwordScanResult`；空 previous → error；H1 自开柄；cancel 同原子 |
| smoke | 扩 `nl_scan_smoke`：自写 dword → first → 改值 → next 收敛；或静态地址表 next |
| Worker | `lastHits_`；`startExactScan` 清空后 first；`startExactNextScan(pid,valueText)` 用 lastHits_；成功写回 |
| 壳 | `nextScanRequested`；`setNextScanEnabled(bool)`；独立「再次扫描」钮 |
| MainWindow | 接 next 信号；`onStartScan` 仍 first；脱离路径调 `scanWorker_->clearHits()` |

## 6. 验收（过/不过）

| 过 | 不过 |
|----|------|
| smoke：next 能少 hits 或诚实 0 | next 实际全图 first |
| 壳：首扫后再次可点；无 hits 不可点 | 再次=再跑 first |
| 开始扫描清空后再全图 | 开始变成 next |
| 脱离后再次禁用 | 旧 hits 跨 pid 再用 |
| Release 编过 | 半残钮无核 |

## 7. 本刀不做（仍可见）

表改冻 · 变大/变小 · foundlist · D28 · StepOver

## 8. 同刀执行序（**71A 已拍**）

```text
1) 核 nextExact + 扩 nl_scan_smoke
2) ScanWorkerClient：lastHits_ / startExactNextScan / clearHits
3) ScanModePage：独立「再次扫描」+ setNextScanEnabled
4) MainWindow：接线 + 脱离路径 clearHits
5) Release 编通 + smoke；手测挂账 H1–H5
```

### 手测勾选（壳）

| # | 步骤 |
|---|------|
| H1 | 附加 → 首扫已知 dword → 有 hits →「再次」可点 |
| H2 | 改目标值后再次 → hits 减少或诚实 0 |
| H3 | 再点「开始扫描」→ 全图 first（非 next） |
| H4 | 脱离后「再次」禁用；换 pid 不沿用旧 hits |
| H5 | 扫中切 A → 不无故停（D16） |

## 9. 磨合收口 / 挂起

| 项 | 状态 |
|----|------|
| 范围/同刀/细则/边界/执行序 | **齐（66A–71A）** |
| 产品码 | **已写（本刀）** |
| **72B** | **已解封开搞** |

## 10. 待办

| 顺序 | 项 |
|------|-----|
| 0–4 | 66A–71A → **已拍** |
| 5 | 执行 → **done** |
| 6 | 手测 H1–H5 → **OK**（再次扫描 · 2026-12-12） |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 66A–71A |
| 2026-12-12 | 72B：挂起执行；改磨邻域 |
| 2026-12-12 | 解封开搞：`nextExact` + Worker/壳/smoke |
| 2026-12-12 | 手测 OK：再次扫描 |
