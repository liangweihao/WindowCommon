# NovusLab · 工程脊梁（架构 SSOT）

> **拍板**：多维度探索选项 **B**（2026-14）· 用户确认「调试为主 + 扫表为辅」  
> **叠**：D2162 功能块（FB）改口 · [feature-blocks.md](../features/INDEX.md) · [doc-writing-rules.md](doc-writing-rules.md)  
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
UI (pages/widgets)
  → SessionState（单一 pid / 相位）
  → Backend clients（协议形，可同进程工人线程）
  → Engine（vendor Titan/Zydis · novus_scan · 将来 wc_*）
```

| 层 | 目录 / 符号 | 允许 | 禁止 |
|----|-------------|------|------|
| **壳 UI** | `NovusLab/src/pages/*` · `widgets/*` · `MainWindow` | 交互、列表、工具栏；发 signal | DebugLoop / ReadProcessMemory / 冻循环 |
| **会话** | `SessionState` · `ProcessAnchor` | 相位、pid、摘要条 | 宿主引擎细节 |
| **调试后端** | `backend/DebugBackendClient` | Attach/Init/步进/断点/反汇窗；工人线程 | 扫表写冻；第二套反汇真理在 B |
| **扫描/表后端** | `backend/ScanWorkerClient` · `AddressTableClient` | first/next、写 dword、冻服务接线 | Titan DebugLoop |
| **检视** | `inspect/InspectHostBridge` · Inspect 页 | PE/Path/API 桥 | 抢调试主场 |
| **引擎** | `third_party/novus_engine` · `novus_scan` | C++ 核、smoke | Qt / 账本 D 号文件 |

**新功能落点规则**：先选层 → 再选/开 **一个** `docs/features/fb-*.md` → 再改对应目录。禁止「新 API = 新 `d*-batch.md`」。

## 3. 与功能块（FB）的关系

| 概念 | 管什么 |
|------|--------|
| **本脊梁** | 代码落哪、谁依赖谁、主辅优先级 |
| **FB** | 用户可感知能力面 + 手测完成定义 + 宿主对照 |
| **账本 D\*** | 历史决策与已归档微切片；**不再**当主开发单位 |

推荐 FB 序（调试主 · 扫表辅）：

1. **FB-CPU**（虚拟反汇）  
2. **FB-BP-Suite**  
3. **FB-MapDump**（停住上下文可视）  
4. **FB-Scan-Core** / **FB-Table-Suite**（辅；主路径清晰即可）

细则排队以 [feature-blocks.md](../features/INDEX.md) 为准；改序须回写该文 + 本 §1。

## 4. 文档生态（降熵）

| 类 | 怎么办 |
|----|--------|
| `docs/features/fb-*.md` | **唯一**开搞单位正文 |
| `docs/*-batch.md` / `d*-*.md` 螺旋 | **归档**：见 [batch-archive-index.md](batch-archive-index.md)；保留不删；禁止同构加厚 |
| `line-L-*.md` · G1/G2/G3 · session-contract | 能力线/核心思路 SSOT；FB 引用它们，不复制成长文 |
| `product-decision-ledger.md` | 拍板与状态；新主节奏条目写 FB/脊梁，不写微滤镜 |

## 5. 高质量生成约束（给 Agent）

1. 改调试：默认只加载 **本脊梁 + 当前 `fb-*.md` + `line-L-debug` + DebugBackend/DebugMode 相关源**；禁止整账本进上下文。  
2. 一轮交付 = **一个 FB 的可手测增量**，不是一个菜单项。  
3. 确认闸门：行为冲突/出口语义才浅磨合；扩展点清晰时 **按 FB 开搞**，勿六步拆到单 Titan 调用。  
4. 重构：先改本文件扩展点表，再挪代码；一次只收敛一层（例：先拆 Debug 页子控件，再动后端）。

## 6. 待办方向（脊梁落地后）

| 序 | 项 | 状态 |
|----|-----|------|
| 0 | 本文 + 规则回写 + batch 索引 | **本轮** |
| 1 | 按 §3 推进 FB-CPU / FB-BP（主） | 开搞中见 feature-blocks |
| 2 | 轻重构：DebugModePage 按「反汇/断点/上下文」分区（仍一 FB） | 待排 |
| 3 | 扫表辅：FB-Scan-Core 主路径文档收敛，不堆滤镜 | 待排 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-14 | 多维探索确认 B；调试主扫表辅；落工程脊梁 |
