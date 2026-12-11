# 新产品 · 已拍板账本

> 产品入口：`WindowCommon/<独立产品目录>/`（目录名待定）  
> 方法：product-behavior-grind · 2026-12-11  
> 状态：`open` = 已拍板未验收 · `done` = 已落地可指产物 · `parked` = 显式挂起

| ID | 已确认期望（口语） | 状态 | 来源 |
|----|-------------------|------|------|
| D1 | 产品入口在 WindowCommon 独立目录；仓 = 共享核 + 产品壳；ForgeLab / NovusDbg 仍各仓 | open | 1A |
| D2 | v0「结合」= 统一大 UI 壳（不是双 exe 启动器） | open | 2B |
| D3 | 节奏：先功能/边界 → 再以 UI/UX 入库推里程；撞墙可回磨合 | open | 节奏 |
| D4 | 主任务 A+B：调试看懂行为 **且** 找值/表驱动 | open | 3 A+B |
| D5 | 前期要总线框；皮可后补；UX 目的 = 能调试、能用、能发现问题 | open | 4C+说明 |
| D6 | 先弄清核心、两端差集、如何补、先补谁，再扩实现 | open | Q5 |
| D7 | 补序：壳导航线框 → 附加 → PE/Path → K2 调试 → K3 扫描 | open | 6A |
| D8 | K2/K3 **不做早期嵌宿主窗**（嵌套税高、细节易丢） | open | 7B |
| D9 | 自有 L-UI + L-会话；L-引擎默认复用；撞墙再自研最小块 | open | 8A |
| D10 | 调试面覆盖目标对齐 Novus CPU 级野心（防做着丢失） | open | 9C |
| D11 | 9C 操作定义 = **全集入账**，≠ 首包实现全集；未做项必须在账本可见 | open | 10A |
| D12 | **同轮两张防丢总账**：A=Novus · **B=ForgeLab**（不是「还没轮到 FL」） | open | 11A |
| D13 | 主结构=**顶栏模式切换** A/B/W；单主窗换中区；会话条常在（12A） | open | 排版 |
| D14 | 启动第一屏=**附加优先空态**；模式条已在，不藏 B（13A） | open | 排版 |
| D15 | 未接通=**灰锚+tooltip+可开账本列表**；禁止默藏（14A） | open | 排版 |
| D16 | B 扫描进行中切走 A：**扫描继续**；底栏任务态可见（15A） | open | 分层 |
| D17 | 断开后主区：**最后一帧只读** + 「重新附加」（16A） | open | 分层 |
| D18 | 未附加点 B：进 B **空布局** + 横幅先附加（17A） | open | 分层 |
| D19 | **M0=18B**：壳+附加+PE+A 子集 + **真扫描→结果→地址表** + 灰锚/断开；真扫进 M0 | open | 首里程 |
| D20 | 临时代号 **NovusLab**；目录建议 `WindowCommon/NovusLab/`（19A） | open | 命名 |
| D21 | M0 引擎：**A=外进程调试后端（P1）+ B=外进程扫描 worker（P3）**（20B） | open | 引擎 |
| D22 | 壳 UI = **Qt Widgets + MSVC**（21A；开搞确认） | open | 栈 |
| D23 | **引擎核心优先复用** Novus/FL：能用就用；用不了就做接口/无头/假控件等适配；**迫不得已**才自研最小块（须书面失败记录）。UI/UX·兼容问题改 NovusLab 壳侧以保证可接 | open | 磨合·引擎准备 |
| D24 | A 调试后端形态 = **子进程 nvheadless（或同源包装）+ 薄 IPC**；不把 dbg 链进壳进程 | open | 磨合·引擎准备 |
| D25 | 引擎对接先落细文档与协议，再按 `m0-engine-prep.md` §8 展开编码 | open | 磨合·引擎准备 |
| D26 | **功能刀驱动架构**：优先级 F1 附加→F2 A 停下→F3 B 扫改→F4 扫中切 A；F5 PE 可并行。无头/worker/管道不单列里程碑，随功能落地 | open | 磨合·功能架构 |
| D27 | F1 选程 = **简易进程列表**（名/pid，可过滤）+ 打开文件调试；不做「仅 PID 框」当主路径、不嵌 FL 选程窗 | open | 磨合·F1 |
| D28 | 下一实现刀 = **F1 真附加/脱离**（Session 真态 + 列表选程 + nvheadless `attach`/`detach`）；F2/F3 其后 | open | 磨合·F1 |

## Open 汇总（未验收 · 按主题）

| 主题 | Open ID | 落地盯梢 |
|------|---------|----------|
| 产品定位 / 仓布局 | D1–D6, D20 | 壳在 `NovusLab/`；双仓引擎仍外置 |
| 不嵌窗 / 复用核心 | D8–D9, D21, D23–D24 | [m0-engine-prep.md](m0-engine-prep.md) |
| 排版 / 分层壳态 | D13–D18 | 线框 + 壳骨架；验收随 F1+ |
| M0 完成定义 | D19, D11–D12 | [milestone-M0.md](milestone-M0.md) · A/B 账本 |
| 功能刀序 | D25–D26 | 准备文档 §8 |
| **下一刀 F1** | **D27–D28** | 选程列表 + 真附加；见准备文档 §8.1 |

闸 2 排版：[product-shell-wireframe.md](product-shell-wireframe.md)  
M0：[milestone-M0.md](milestone-M0.md)  
引擎准备（细）：[m0-engine-prep.md](m0-engine-prep.md) · 协议 [`../NovusLab/protocols/backend-v0.md`](../NovusLab/protocols/backend-v0.md)  
壳骨架：[`../NovusLab/`](../NovusLab/)（Qt+MSVC；后端仍为桩）  
换机环境：[cross-machine-novuslab.md](cross-machine-novuslab.md) · `NovusLab/scripts/init-env.ps1` + `build.ps1`

## 硬边界（摘要）

- 对接 = **账本对接 + 引擎复用（库/IPC）**；≠ HWND 嵌 Novus/ForgeLab。
- 假完整：只画线框却宣称 A+B 已结合；或只做 Novus 账本假装产品已齐；或未刺探 FL/`TMemScan` 就默认自研扫描。
- 自用/离线分析与自用 mod、课堂自练；不做联机外挂投放叙事。

## 相关文档

- [m0-engine-prep.md](m0-engine-prep.md) — **M0 引擎对接准备（碰/不碰·复用序·冒烟·展开序）**
- [capability-ledger-A-novus.md](capability-ledger-A-novus.md) — A 链（调试）
- [capability-ledger-B-forgelab.md](capability-ledger-B-forgelab.md) — B 链（扫描/表）**与 A 同轮、同级**
- [product-shell-wireframe.md](product-shell-wireframe.md) — 总线框（闸 2）
- [milestone-M0.md](milestone-M0.md) — 首里程完成定义
- [INTEGRATION.md](INTEGRATION.md) — 共享核集成（既有）
