# NovusLab · 进度同步（2026-12-13 · **功能块改口**）

> **用途**：换会话 / 换机 / 换 Agent 时的 **任务同步 SSOT**。  
> **不是**宿主全集完成声明。

---

## 0. 策略改口（硬）

| 废止 | 改用 |
|------|------|
| `Dxxxx` ★A+B 微切片螺旋（一刀一 md / 一菜单项）当主节奏 | **功能块 FB**（一块 = 可感知能力面） |
| 用 usecase 绿 / 编通冒充「对齐了」 | 每块写 **手测完成定义**；对照宿主仍欠 |

细则：[`feature-blocks.md`](feature-blocks.md)

已生成的 d702–d2161 切片文档/菜单 **归档保留**，**禁止**再跑同构 `_gen_d*` 加厚。

---

## 1. 当前功能块

| 块 | 状态 | 文档 |
|----|------|------|
| **FB-CPU** 虚拟滚动反汇 + CIP 高亮 | **开搞 · 编通待手测** | [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| **FB-BP-Suite** 主路径 Soft/HW/Mem/条件 | **开搞 · 编通待手测** | [fb-bp-suite.md](fb-bp-suite.md) |
| **FB-Table-Suite** 冻/存盘主条 | **开搞 · 编通待手测** | [fb-table-suite.md](fb-table-suite.md) |
| FB-MapDump | 排队 | feature-blocks.md |
| FB-Scan-Core | 排队 | feature-blocks.md |

### 旧螺旋截点（归档）

- 手测收口过：D782–D1661 等（子集 ≠ 宿主）  
- 编通未口令：D622–D781、D1662–D2161 —— **不再续螺旋**

---

## 2. 续作

1. Release 编通后手测 FB-CPU（滚续解 / CIP 高亮 / 跳转）  
2. 手测 FB-BP 主条 + FB-Table 主条（归档不挡主路径）  
3. 禁止擅自 commit/push  

---

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | 用户改口：停切片堆文件 → 功能块；开 FB-CPU |
| 2026-12-13 | 开搞代码：BP/Table 主条 + CIP 高亮；文档同步 |
