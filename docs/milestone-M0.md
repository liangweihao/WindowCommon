# NovusLab · 首里程 M0（已确认 · 18B + 19A）

> 临时代号：**NovusLab**（`WindowCommon/NovusLab/`）  
> 相对 18A：M0 **含真扫描闭环**（扫→结果→一表）——按 **阶段对齐 ForgeLab 参考**，不是「最小假扫」。  
> **真化顺序（D23 · 42A）**：**锚定/真附加 → A 调试阶段（对齐 Novus）→ B 扫描阶段（对齐 FL）**；**wc_pe/W 可并行或后插**（权重≠主链）。  
> **方法（D37）**：**按阶段**，不按「最小」；阶段可重；未做项留在账本可见（D11）；终态对齐参考。  
> 传输（D25/D28）：parked。  
> **现况**：扫链 D49/D51/D52 + 调试多切片手测 OK；节奏已改 **FB + 工程脊梁**（D2162/D2163）；**调试为主、扫表为辅**。  
> **待办**：按 FB 关主列（CPU/BP/MapDump）再辅列扫表；禁 batch 螺旋；W/API；D28 parked。 · 脊梁：[novuslab-architecture.md](novuslab-architecture.md)  









> 契约：[novuslab-session-contract.md](novuslab-session-contract.md) · 账本：[product-decision-ledger.md](product-decision-ledger.md)

## 完成定义（可手测）

图例：`[x]` 壳骨架已可手测（仍可为桩）· `[ ]` 真链路未完成  
说明：下列是 **M0 阶段要对齐的参考面**；灰锚/「后」项仍在能力账本，禁止因阶段未做而默删。

### 壳与会话
- [x] 主窗顶栏 + 会话条 + 模式 A/B/W（不嵌宿主）— **壳✅**
- [x] 启动附加优先空态；未附加进 B 有横幅（D14/D18）— **壳✅**
- [x] 附加：锚定真 pid/路径/arch（D33 码已编；**手测本轮挂起**）
- [x] 断开：最后一帧只读 + 「重新附加」（D17）— **壳✅（锚定态）**
- [x] 灰锚可点 → 未接通说明 + 账本 ID（D15）— **壳✅**

### 阶段 A · 调试（对齐 Novus 参考 · 非「最小」收口）
- [x] 进入调试会话（D50 Attach + D55 Init★A/★B + D61 DLL Init ★A **手测 OK**）
- [x] 停住与运行控制子集（首停 + continue + StepOver + StepInto；**手测 OK**）
- [x] 停住后：IP 附近反汇 + 寄存器（D50；**手测 OK**）
- [x] 断点族 + D64 条件/mod/导出/Graph草图/Source行号 **手测 OK**；全量 exprfunc/Trace/完整 CFG 仍可见
- [x] 脱离/停止出口（D39；随 D50 手测）— 失败 teardown 等加厚仍可见

### 阶段 B · 扫描（对齐 ForgeLab 参考）
- [x] 真内存扫描精确值 vtDword（D49；**手测 OK**）
- [x] 结果列表 → 再过滤（D51 NextScan；**手测 OK**）
- [x] 地址表：加入 / 改值或锁定（D52；**手测 OK**）
- [x] 扫中切 A：扫描继续 + 底栏任务态（D16；**手测 OK**）
- [ ] 指针扫等「后」项账本可见（F-07…）

### 检视 W（可并行/后插 · 非主链权重）
- [ ] PE 概览一屏可读（W-01 · `wc_pe_*`）— 文档 [line-L-inspect.md](line-L-inspect.md)；**码未接（I1）**
- [ ] Path（W-02）— **I4 parked**；灰锚→NovusDbg/`wcpath`（见 line-L-inspect）
- [ ] API（W-03）— 文档已展开；**I3 α+R1+V2 已拍；码未接**

## 明确不进「假装做完」
禁止：用假扫/假停住宣称阶段完成；禁止嵌宿主窗；禁止默删账本项。  
精皮 / 驱动·FLVM 开箱 / 双反汇真理 等仍按账本后置或禁止（G3）。

## 引擎怎么接（准备）

细案：[m0-engine-prep.md](m0-engine-prep.md) · 协议：[../NovusLab/protocols/backend-v0.md](../NovusLab/protocols/backend-v0.md)  
能力线：[novuslab-capability-lines.md](novuslab-capability-lines.md) · 账本 D23+

## 下一里程暗示
- **文档**：D24 回写后 → 补 **L-检视**；手测挂起  
- **码**：全量 exprfunc / Trace / 完整 CFG；扫线（指针/多类型）；W API 加厚  








- 传输未定：D28 parked；同进程过渡风险见 P-A6/D40  
- 阶段加深：按能力账本「近」加厚，不是另起最小子集冒充实齐
