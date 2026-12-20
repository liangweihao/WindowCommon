# 产品边界 · 调试壳主场（原「路线 C」已降级）

> **2026-12-22 初拍**：用户「C 自主推进」——整壳 UX 一比一 NovusDbg。  
> **2026-12-22 降级（用户）**：放弃「在 NovusLab 里改壳对齐宿主」；**调试 GUI 主场改回 NovusDbg 原树扩展**。启发：在已有逻辑上改，比从零再写一套壳代价小得多。  
> **方法**：[`product-boundary-margin`](file:///C:/Users/Administrator/.cursor/skills/product-boundary-margin/SKILL.md) — 疼在编排/壳对齐 → 降级换主场，禁止假装还能硬啃。

## 1. 两场（须分开谈）

| 场 | 主场（降级后） | 不是 |
|----|----------------|------|
| **调试 GUI / 人机手感** | **`D:\code\NovusDbg`** 原树扩展（CPU/断点/虚拟表已在） | 在 NovusLab 再造 AbstractTableView / 四分格一比一 |
| **核 / 协议 / Agent / 扫表辅线** | WindowCommon · NovusLab（vendor Titan、MCP、扫表、会话试验） | 用 Lab 壳冒充「已对齐宿主全集」 |

## 2. 降级后怎么走

```text
需要完整调试手感 / 新 CPU UX
  → 直接在 NovusDbg 改（gui/dbg），验收以宿主为准
引擎真 bug / 可回馈
  → 拷贝树或宿主修 → 按 D42 回馈另一边（最小 diff）
NovusLab
  → 保留：皮核分离试验、MCP、扫表、会话；调试 GUI 不再冲「一比一」
禁止
  → 再开 G-UX-CPU-PANE / 整壳仿宿主层包当队首
  → 把「Lab 加厚 GUI」写成已追上 NovusDbg
```

## 3. 与旧拍板的关系

| 旧文 | 降级后 |
|------|--------|
| D8 不嵌宿主主窗 | **仍成立**（不把 NovusDbg 嵌进 Lab） |
| D42 vendor 拷贝、禁拿宿主当 Lab 试验场 | **GUI 扩展改在宿主**；引擎试验仍可拷贝树；真 bug 回馈 |
| 路线 C / G-CPU-VIRT / G-UX-CPU-PANE | **C 砍**；G-CPU-VIRT 码可留作试验，**不进「对齐完成」**；G-UX-CPU-PANE **不开** |
| skin-core-multiclient | 核服务方向可继续；**皮 ≠ 第二套 x64dbg** |

## 4. 对照（收口）

| 宿主 | 取块 | 关系 | 仍欠 |
|------|------|------|------|
| 【NovusDbg】 | 整棵 GUI+dbg | **有意差异**：Lab 不再复刻；扩展在原树 | — |
| 【自有】 | NovusLab / MCP / 扫表 | 辅线与协议试验 | 外进程核等按原矩阵 |

## 5. 队首含义

- **调试 UX 下一刀**：到 **NovusDbg 仓**开，不在本矩阵用 G-UX-* 仿壳顶队首。  
- **WindowCommon 队首**：回到核/异常/引用/扫表等；仿壳项标 **砍（换主场）**。
