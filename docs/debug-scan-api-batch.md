# NovusLab · D65 扫线+API（A+B **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** ForgeLab 全扫描模式 / Novus API 时间线已齐。  
> **主题**：相对 ForgeLab/NovusDbg 仍差一截——本刀只收两处可用缺口。  
> **已拍**：用户「先做 A+B」→ **手测 OK**（2026-12-13）。

## 对照表（D34§8）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A 多宽度/变动** | 【ForgeLab】 | F-03/F-04；`TMemScan.firstscan`/`NextScan` + `commontypedefs` 宽度/比较类；C++ `Exact*Scanner`（E1） | **复刻子集**（Byte/Word/Dword/Qword + 精确/变动/未变） | 未知初始、增减、区间、浮点、字符串、AOB 深模式、foundlist 文件态 |
| **B API 命中策略** | 【自有】（旁路对照 WC `wc_api` / 账本 W-03） | `InspectHostBridge` SoftBP 探针闸 | **有意差异**：可关闸停只记日志；非 NovusDbg 日志断点全集 | Novus 日志断点/命令条件；完整 API 时间线 GUI |

## 交付

| 项 | 内容 |
|----|------|
| **A** | 扫描宽度 Byte/Word/Dword/Qword；再次：精确 / 变动 / 未变 |
| **B** | W 页「API 命中闸停」开关；取消=只记日志不停闸 |

## 不做（仍可见 · 召回用）

多级指针 · AA/Lua/DBK · 全量 exprfunc · 完整 Trace/Path · 完整 CFG · 外进程传输 · 地址表多宽度

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | A+B 开搞编通 |
| 2026-12-13 | **手测 OK**；补对照表 |
