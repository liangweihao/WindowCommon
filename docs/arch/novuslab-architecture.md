# NovusLab · 工程脊梁（架构 SSOT）

> **拍板**：多维度探索选项 **B**（2026-14）· 用户确认「调试为主 + 扫表为辅」  
> **叠**：D2162 改口 · [INDEX.md](../features/INDEX.md)（`M-*` 待办/已完成）· [doc-writing-rules.md](doc-writing-rules.md) §6～§7 防零散  
> **目的**：稳定扩展点 + 低上下文税 + 高质量生成落点——**禁止**再按 Dn 微刀长目录。  
> **本文件不写产品行为码**；挪文件/拆模块须另开 FB 或显式重构刀。

## 1. 优先级（硬）

| 优先级 | 线 | 含义 |
|--------|-----|------|
| **P0 主** | L-调试 / 【NovusDbg】 | 默认排期、默认 FB、默认 Agent 上下文 |
| **P1 辅** | L-扫描表 / 【ForgeLab】 | 主路径可用即可；加厚排在调试 FB 之后 |
| **P2 后** | L-检视 W / PE·Path·API | 不挡 A/B 主链 |

冲突时：**保调试主路径手感**，扫表只保「扫→再过滤→表改冻」清晰，不追菜单组合爆炸。

## 2. 运行时分层（落点契约）

```text
多客户端皮（Qt · MCP · 将来 CLI）
  → 协议 backend-v0（终态连统一核服务）
  → SessionState（单一 pid / 相位）
  → Backend clients（协议形；过渡=同进程工人线程 D40）
  → Engine（vendor Titan/Zydis · novus_scan · 将来 wc_*）
```

| 层 | 目录 / 符号 | 允许 | 禁止 |
|----|-------------|------|------|
| **壳 UI（皮）** | `NovusLab/src/pages/*` · `widgets/*` · `MainWindow` | 交互、列表、工具栏；发 signal | DebugLoop / ReadProcessMemory / 冻循环 |
| **MCP 客户端** | `mcp/novuslab_mcp.py` · `McpBridge`（过渡经 GUI） | Agent 工具面；终态直连核 | 另立业务真理 |
| **会话** | `SessionState` · `ProcessAnchor` | 相位、pid、摘要条 | 宿主引擎细节 |
| **调试后端** | `backend/DebugBackendClient` | Attach/Init/步进/断点/反汇窗；工人线程 | 扫表写冻；第二套反汇真理在 B |
| **扫描/表后端** | `backend/ScanWorkerClient` · `AddressTableClient` | first/next、写 dword、冻服务接线 | Titan DebugLoop |
| **检视** | `inspect/InspectHostBridge` · Inspect 页 | PE/Path/API 桥 | 抢调试主场 |
| **引擎 / 统一核** | `third_party/novus_engine` · `novus_scan` · 将来 NovusCore | C++ 核、smoke、外进程服务 | Qt / 账本 D 号文件 |

**皮核多客户端 SSOT**：[skin-core-multiclient.md](skin-core-multiclient.md)（G-CORE-SVC）。

**新功能落点规则**：先选层 → 在对应 **`M-*.md` 待办**写条目 → 加厚写入**已有父** `fb-*.md`（无父面才新开）→ 再改对应目录。禁止「新 API = 新 `d*-batch.md` / 新微 `fb-*.md`」。

## 3. 与功能块（FB）的关系

| 概念 | 管什么 |
|------|--------|
| **本脊梁** | 代码落哪、谁依赖谁、主辅优先级 |
| **`M-*.md`** | **主枢纽**：待办 / 已完成任务账本（按大功能模块） |
| **`fb-*.md`** | **大能力面**说明书（对照 · 手测 · 落点）；同类加厚并入，禁一薄刀一文 |
| **账本 D\*** | 历史决策与已归档微切片；**不再**当主开发单位 |

推荐大面序（调试主 · 扫表辅）：

1. **CPU / CIP**（虚拟反汇 + 高亮跟跳）  
2. **BP-Suite**  
3. **MapDump**（停住上下文可视）  
4. **Scan-Core / Table-Suite**（辅；主路径清晰即可）

细则排队以 [INDEX.md](../features/INDEX.md) 为准；文档聚合规则见 [doc-writing-rules.md](doc-writing-rules.md) §6～§7。

## 4. 文档生态（降熵）

| 类 | 怎么办 |
|----|--------|
| `docs/features/M-*.md` | **任务 SSOT**：待办 / 已完成 |
| `docs/features/fb-*.md` | 大能力面聚合说明；**禁止一薄刀一文件** |
| `docs/*-batch.md` / 微 D 螺旋 | **禁止再增**；旧文无用即删 |
| `line-L-*.md` · G1/G2/G3 · session-contract | 能力线/核心思路；`M-*`/`fb-*` 引用，不复制成长文 |

## 5. 高质量生成约束（给 Agent）

1. 改调试：默认只加载 **本脊梁 + 对应 `M-*.md` + 父 `fb-*.md` + DebugBackend/DebugMode 相关源**；禁止整账本进上下文。  
2. 一轮交付 = **一个大能力面的可手测增量**（写进同一 `M-*` / 父 fb），不是一个菜单项另开一文。  
3. 确认闸门：行为冲突/出口语义才浅磨合；扩展点清晰时 **按模块开搞**，勿六步拆到单 Titan 调用。  
4. 重构：先改本文件扩展点表，再挪代码；一次只收敛一层（例：先拆 Debug 页子控件，再动后端）。  
5. **发现文档已碎**：先并回父文档并删微文件，再继续加厚。

## 6. 待办方向（脊梁落地后）

| 序 | 项 | 状态 |
|----|-----|------|
| 0 | 本文 + 规则回写 + batch 索引 | **本轮** |
| 1 | 按 §3 推进 FB-CPU / FB-BP（主） | 开搞中见 feature-blocks |
| 2 | 轻重构：DebugModePage 按「反汇/断点/上下文」分区（仍一 FB） | **待你编译**（G-UX-DEBUG-PANE） |
| 3 | 扫表辅：FB-Scan-Core 主路径文档收敛，不堆滤镜 | 待排 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-14 | 多维探索确认 B；调试主扫表辅；落工程脊梁 |
| 2026-12-17 | 磨合确认 A：调试页三槽（左断点 / 中反汇 / 右寄存器+这一停 Tab）；扫表仍另页；G-T5-WALK 不磨 |
| 2026-12-17 | 磨合确认 A（细交互）：中槽薄条跟 RIP；命令进右键/顶栏；历史在「其余」 |
| 2026-12-17 | 磨合确认 A（主路径）：运行条附加/打开/进入调试；打开文件默认不弹窗 |
| 2026-12-17 | 磨合确认 A（壳字）：Tab 去字母；会话条一行；CIP 进会话条；底栏变矮 |
| 2026-12-21 | 皮·统一核·多客户端（Qt/MCP）；跨端=多客户端+可远程连核；见 skin-core-multiclient |
| 2026-12-21 | **设置=独立浮动窗**（`makeIndependentDialog`+`show()`，禁 `exec()`/模式 Tab）；见 product-shell · fb-meta-shell · doc-writing-rules §9 |
