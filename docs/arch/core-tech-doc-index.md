# ForgeLab / NovusDbg / WindowCommon · 核心技术文档索引（防漏）

> **D26**：NovusLab 依赖两边核心思路；**有能力账本 ≠ 有核心技术思路**。  
> 本页是 **索引 + 缺口表**。缺的必须补成「给 NovusLab 可引用」的文档，禁止只靠聊天记忆。

状态：`有` = 可点开读 · `弱` = 有碎片但不够当产品 SSOT · `缺` = 必须补

---

## 1. WindowCommon（共享核 · 本仓）

| 主题 | 文档 | 状态 |
|------|------|------|
| 集成 / 相对路径 / C API | [INTEGRATION.md](INTEGRATION.md) | 有 |
| PE 引擎（pe-parse） | README · third_party | 有（偏工程） |
| Path / CAP-A | README · `wc_path_*` / `wc_api_*` | 有（偏功能说明） |
| NovusLab 产品决策 | [product-decision-ledger.md](product-decision-ledger.md) | 有 |
| **文档书写规则（done≠全集·对照表·FB）** | [doc-writing-rules.md](doc-writing-rules.md) | **有**（2026-12-14 叠 FB/脊梁） |
| **工程脊梁（分层·主辅·生成落点）** | [novuslab-architecture.md](novuslab-architecture.md) | **有**（2026-12-14 · 多维探索 B） |
| **功能块排队** | [feature-blocks.md](../features/INDEX.md) | **有**（调试主·扫表辅） |
| **batch 归档索引** | [batch-archive-index.md](batch-archive-index.md) | **有**（螺旋只读） |
| A/B 能力防丢 | [capability-ledger-A-novus.md](capability-ledger-A-novus.md) · [capability-ledger-B-forgelab.md](capability-ledger-B-forgelab.md) | 有（**能力清单**，不是引擎思路） |
| 换机编壳 | [cross-machine-novuslab.md](cross-machine-novuslab.md) | 有 |
| **调试核心思路 → NovusLab（G1）** | [core-tech-novus-debug.md](core-tech-novus-debug.md) | **有**（含签名/态/协议锚） |
| **扫描/表核心思路 → NovusLab（G2）** | [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md) | **有**（含 FirstScan/句柄/协议锚） |
| **复用 / 自研 / 禁止（G3）** | [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md) | **有**（2026-12-12） |
| **会话契约与已知坑（D36）** | [novuslab-session-contract.md](novuslab-session-contract.md) | **有**（真值表 · P-A\*） |
| **能力线总图（D38）** | [novuslab-capability-lines.md](novuslab-capability-lines.md) | **有**（重合/差异/冲突 · 流程说明） |
| **L-调试展开** | [line-L-debug.md](line-L-debug.md) | **有**（D50 手测 OK；加厚仍可见） |
| **L-扫描表展开** | [line-L-scan.md](line-L-scan.md) | **有**（D49/D51/D52 手测 OK） |
| **L-检视展开** | [line-L-inspect.md](line-L-inspect.md) | **有**（PE/Path/API · HostOps↔D50 · I2 草稿） |
| 扫/调试/表接线 | [scan-stub-replace.md](scan-stub-replace.md) · [debug-shell-wire.md](debug-shell-wire.md) · [address-table-wire.md](address-table-wire.md) | **有** |

---

## 2. NovusDbg（调试链 · A）

| 主题 | 文档 | 状态 | 说明 |
|------|------|------|------|
| 功能全集（上游口径） | `NovusDbg/docs/introduction/Feature-set.md` | 有 | 能力列表；**不是**「我们怎么接进 NovusLab」 |
| 命令/断点/表达式… | `NovusDbg/docs/commands/**` · `introduction/*` | 有 | 用户手册级，量大 |
| GUI 视图 | `NovusDbg/docs/gui/views/*` | 有 | |
| 与 WC | `NovusDbg/docs/WindowCommon.md` | 有 | 插件/Path 同步 |
| 脚本引擎计划 | `NovusDbg/script-plan.md` | 有 | 局部设计 |
| 课堂 / 插件课 | MyAgents `skills/x64dbg-lesson/*` | 有 | 课与坑，不全是引擎 SSOT |
| **调试核心技术思路（给 NovusLab）** | [core-tech-novus-debug.md](core-tech-novus-debug.md) | **有** | G1 |
| **外进程调试后端怎么抽** | [`../NovusLab/protocols/backend-v0.md`](../NovusLab/protocols/backend-v0.md) | **弱** | 消息草稿 + G1 锚；传输 D28 parked |

---

## 3. ForgeLab（扫描/表链 · B）

| 主题 | 文档 | 状态 | 说明 |
|------|------|------|------|
| 品牌/驱动改名进度 | `ForgeLab/OWN-BRAND.md` | 有 | |
| 换机运行/编译 | `ForgeLab/docs/cross-machine-portability.md` · MyAgents 同主题 | 有 | |
| 与 WC | `ForgeLab/docs/WindowCommon.md` | 有 | |
| ceserver / Android 工具 | `docs/ceserver-playbook.md` · `android-toolkit.md` | 有 | 旁路 |
| **CE/FL 仓内模块地图** | MyAgents `skills/cheat-engine/repo-map.md` | 有 | 分层旁证；目录对应 FL `*.pas` |
| 自编可行性 | `own-build.md` · `build-lazarus.md` | 有 | |
| 学习路径 | `learning-path.md` | 有 | 教程向 |
| **扫描/地址表核心技术思路（给 NovusLab）** | [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md) | **有** | G2 |
| **外进程扫描 worker 怎么抽** | [`../NovusLab/protocols/backend-v0.md`](../NovusLab/protocols/backend-v0.md) | **弱** | 同上 |

---

## 4. 缺口（D26）

| 缺口 ID | 缺什么 | 状态 |
|---------|--------|------|
| G1 | Novus → NovusLab 调试核心思路 + 切开 | **已补** → [core-tech-novus-debug.md](core-tech-novus-debug.md) |
| G2 | ForgeLab → NovusLab 扫描/表 + worker | **已补** → [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md) |
| G3 | 复用 / 自研 / 禁止对照 | **已补** → [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md) |
| G4 | 本机未入库笔记 | 未扫 |

**能力总账 A/B 不能代替 G1/G2/G3**。

---

## 5. 文档落点

| 文档 | 覆盖 |
|------|------|
| [core-tech-novus-debug.md](core-tech-novus-debug.md) | G1 |
| [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md) | G2 |
| [core-tech-reuse-boundary.md](core-tech-reuse-boundary.md) | G3 |

## 6. 与开码节奏（D27 / D29 / D30）

**现况（2026-12-12）**：G1/G2/G3 齐；D33 锚定已编；**D49/D51/D52 扫链 + D50 调试手测 OK**；D44/D48 编通已过；L-检视已展开（见 line-L-inspect）。

| 约束 | 含义 |
|------|------|
| 文档保真 | 事实可指回源码/上游文档；禁止聊天编造当 SSOT |
| 发现问题/创新 | UX/壳可与宿主不同，差异须写明 |
| 服务 NovusLab | 服务于壳会话 + 外进程边界（D8/D9/D21） |

### 文档卫生（D30 · 强制）

1. **现况** 2. **待办方向** 3. **回写义务**（本页状态 + M0 / ledger / README）

### 出处（D34 / D35 · 强制 · 新行）

open / 磨合子项 / 开搞切片须标：**父 · 取自 · 依据 · 是否新能力**。  
取自/依据若涉及 NovusDbg/ForgeLab：须写清 **模块/符号/分层**（或「对照 xxx、本刀用 yyy」），禁止只写仓名。见 [product-decision-ledger.md](product-decision-ledger.md)#出处规则d34。

### 待办方向

| 顺序 | 项 |
|------|-----|
| 0 | G1/G2/G3 · L-调试/L-扫描 · 接线文 **已齐**；D24 现况回写 **本轮** |
| 1 | L-检视 **已落**；继续磨 **I2 HostOps 适配** |
| 2 | 调试加厚 / D16 专项；D33 手测挂起 |
| — | D28 传输；G4 未入库笔记 | parked / 后 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | G1/G2 初版；本表缺→有 |
| 2026-12-12 | 33A：G1/G2 加厚；G3 新建；G3 弱→有 |
| 2026-12-12 | 37A：D34 出处规则入 ledger；本页指针 |
| 2026-12-12 | D24 回写：对齐 D49/D50；标 L-检视缺 |
