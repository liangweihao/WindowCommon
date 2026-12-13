# NovusLab · 条件断点（D57 · ★C **手测 OK**）

> **主题**：在已有【NovusDbg】SoftBP（D54）上加 `breakCondition`，命中时按表达式决定是否闸停。  
> **宿主标（D34§7）**：对齐 **【NovusDbg】** 断点 `breakCondition`；**不是**【ForgeLab】扫表。  
> **父**：D54 SoftBP 手测 OK · N-05/N-27 · G1 · [debug-simple-bp.md](debug-simple-bp.md) · [line-L-debug.md](line-L-debug.md)  
> **已拍 ★C**：用户「全量开搞」——对接 NovusDbg **ExpressionParser** 现成源码（D42 vendor 拷贝）+ Lab Titan 原子面 → **手测 OK**。  
> **【自有】**：用户 BP 表（址+条件）+ SoftBP 回调求值 + `enterStopGate`；`third_party/novus_expr` Lab 适配。  
> **不做（仍可见）**：HW 断点 · 日志/命令条件 · DLL Init · 全量 Novus `value.cpp` 符号/API/插件函数表

## 1. 现况（编号）

| ID | 可见/可知 | 依据 | 宿主标 |
|----|-----------|------|--------|
| S1 | SoftBP：双击下断→列表→命中闸→可删 | D54 手测 OK | 【NovusDbg】`SetBPX` |
| S2 | 列表可显示条件；「设条件」对话框 | D57 ★C 码 | 【自有】 |
| S3 | 命中：`NlGetConditionValue`；0 穿过、非 0/-1 进闸 | `onUserBpCallback` | 【NovusDbg】语义 |
| S4 | 表达式机=vendor `ExpressionParser` + Lab `valfromstring_noexpr` | `novus_expr` | 【NovusDbg】+【自有】 |
| S5 | `nl_expr_smoke` 数字/比较/逻辑/变量 OK | 编通冒烟 | 核 |

## 2. 评测

| ID | 评 | 为何 |
|----|----|------|
| S1 | 可接受 | SoftBP 底座齐 |
| S2–S4 | 本刀目标 | ★C 已接；待手测寄存器/内存条件 |
| S5 | 可接受 | 无调试目标时数字表达式已绿 |

## 3. 距离

已接：**下断 → 设条件 → 命中求值 → 假续跑 / 真或错闸停 → 列表可见条件**。  
未接：Novus 全量 `exprfunc`（`mod.*` 等）、符号名、日志/命令条件。

## 4. 现在 / 优化后

**现在（★C 码）**：条件串走【NovusDbg】ExpressionParser；原子经 Titan（寄存器 / `[expr]` 读内存 / 数 / `true`/`false`）。

**优化后验收心智**：
```text
双击 SoftBP → 选中 →「设条件」输入如 rax==0
  → 命中：条件真/求值错 → enterStopGate
  → 条件假 → 不进闸（日志「穿过」）
  → 空条件 = 同 D54 必停
```

## 5. 邻域一瞥

| 未磨的面 | 不管会怎样 | 建议 |
|----------|------------|------|
| HW / 日志条件 / 命令条件 | 只有 SoftBP breakCondition | 仍后 |
| 全量 Novus exprfunc / 符号 | `api.*` / `mod.*` 等会求值失败→强制停 | 另刀加厚 |
| W 文档 | M0 纸面 | 文档刀 |

## 6. 范围（★C **已确认**）

| 选项 | 选它得到 | 代价 / 不做 | 风险 |
|------|----------|-------------|------|
| A | 命中计数 | 无表达式 | — |
| B | 迷你寄存器相等 | 假表达式 | — |
| **C ★本刀** | **vendor ExpressionParser + Lab Titan 原子 + SoftBP 条件** | 不做全量 value.cpp/符号/插件函数；HW/日志条件仍后 | 半残原子面须诚实标；符号条件会 -1 强制停 |

## 7. 验收（★C **手测 OK**）

| 过 | 不过 |
|----|------|
| 空条件：行为同 D54 必停 | 回归坏了 |
| `1` / `0`：真停 / 假穿过 | 假仍停 |
| `rax==0`（或当前可见寄存器）可验 | 寄存器条件总 -1 |
| 列表可见条件；可删；脱离清空 | 暗条件 / 残留 |
| `nl_expr_smoke` 绿 | 核回归 |

## 8. 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | 磨合 + ★C + 码 + 手测 → **done** |
| — | exprfunc/符号/HW/日志条件仍可见 |
| **P-cond-help**（**低优 · parked**） | **条件语法帮助工具**：可查询全部断点条件语法 + 说明/用法示例（寄存器、`[mem]`、比较/逻辑、变量、`true`/`false`；日后含 exprfunc）。形态待定（独立小窗 / 帮助页 / 离线索引）。**不进本阶段主链。** |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D16 专项手测 OK |
| 2026-12-12 | D57 开磨；默磨 ★A=命中计数 |
| 2026-12-12 | 用户改拍 ★C「全量开搞」；vendor `novus_expr` + SoftBP 接线；编通+smoke 绿 |
| 2026-12-12 | ★C **手测 OK** |
| 2026-12-12 | 用户加 **P-cond-help** 低优待办：条件语法查询帮助工具 |
