# NovusLab · 可复用引擎 vs 自研壳 vs 禁止（G3）

> 裁决 D8/D9/D21：不嵌宿主窗 · 引擎复用 · 外进程后端/worker  
> 结构：现况 · 核心对照 · NovusLab 切开 · 待办方向（D30）  
> 细节保真：[core-tech-novus-debug.md](core-tech-novus-debug.md)（G1）· [core-tech-forgelab-scan.md](core-tech-forgelab-scan.md)（G2）  
> 能力防丢：[capability-ledger-A-novus.md](capability-ledger-A-novus.md) · [capability-ledger-B-forgelab.md](capability-ledger-B-forgelab.md)

## 1. 现况

| 项 | 事实 |
|----|------|
| 壳 | `WindowCommon/NovusLab/` Qt Widgets；**D33 进程锚定已编过**（Running=已锚定≠调试） |
| 引擎 | 宿主仍在 NovusDbg/FL；**D42** 前期 Titan+Zydis **vendor 拷贝**进 WC（不外指改原树）；终态仍可外进程（D21） |
| 协议 | `NovusLab/protocols/backend-v0.md`（D39 detach/stop；**D40** 同进程工人线程过渡）；传输 D28 parked |
| 会话契约 / 坑 | [novuslab-session-contract.md](novuslab-session-contract.md)（P-A1…；SSOT） |
| G1/G2 | 已加厚；本文给 **跨两边裁决表** |
| 冲突默认 | 反汇主场=A；单一会话 pid；表驱动改值归 B（见 B 账本冲突节） |

## 2. 核心对照（复用 / 自研 / 禁止）

| 主题 | 复用（进后端 / worker / WC） | 自研（壳 · 会话 · UX） | 禁止 |
|------|------------------------------|------------------------|------|
| 附加会话 | Titan `AttachDebugger` / `InitDebugW`；或锚定档 WinAPI | 附加对话框、会话条、失败/断开文案、Phase | HWND 嵌 Novus/FL；A/B 各附各的 pid |
| 脱离 | `DetachDebuggerEx`（留活）/ `StopDebug`（可杀）（D39） | D17 最后一帧只读、「重新附加」；两钮 | 只藏 UI 假装已脱离；detach 单绑 Stop |
| 停住快照 | 调试事件 → rip/regs（后端或 **D40 工人线程**） | A 区展示、灰锚未接通 | **UI 线程**跑完整 DebugLoop；把过渡写成终态外进程 |
| 反汇主场 | Zydis 等经 **A 后端** | CPU 主视图布局（N-04/29） | B 再立第二套反汇真理（F-09） |
| 简单断点 | 宿主断点命令/引擎 | 断点列 UI、灰锚条件断点 | M0 假装条件断点已通 |
| memscan | `TMemScan` first/next/terminate 或等价扫 | 扫描表单、任务态、D16 切走仍显示 | 嵌 FL 主窗；壳内重写完整 CE |
| 地址表 | 结果语义 / 可选复用表逻辑 | 表 UX、改值/锁定入口 | 与 A patch 混成无主场的「乱改」 |
| 进程句柄 | ProcessHandler / TitanOpenProcess 思路 | 会话持有 **一个 pid** | UI 线程长期占调试循环 |
| PE / Path / API | `wc_pe_*` / `wc_path_*` / `wc_api_*` | 检视 W 布局 | 为看 PE 去嵌宿主 |
| 脚本 / 插件 | 后置；策略统一前不抽 | 灰锚入口保留在账本 | v0 双脚本引擎互漂 |
| 驱动 / DBK / FLVM | 后置 | 设置里可灰锚 | M0 开箱依赖驱动 |
| 传输 | （未定）管道/TCP/stdio | 客户端桩 → 真客户端 | 未磨合就锁死一种当教条 |

**一句话**：宿主负责「算得对、停得住、扫得动」；壳负责「人怎么用、任务怎么露、账本怎么不丢」；中间只留协议，不留 HWND。

## 3. NovusLab 切开

```text
                    ┌─────────────────────────────────────┐
                    │  NovusLab 壳 (Qt)                    │
                    │  会话条 · A/B/W · 灰锚 · 任务态      │
                    └──────────────┬──────────────────────┘
                                   │ 协议 (D28 parked)
              ┌────────────────────┼────────────────────┐
              ▼                    ▼                    ▼
        调试后端(P1)         扫描 worker(P3)         WC 库
        Titan/Zydis…         memscan 等价            wc_pe/path/api
              │                    │
              └──────────┬─────────┘
                         ▼
                   同一目标进程 (pid)
```

| 裁决场景 | 怎么判 |
|----------|--------|
| 「能不能嵌宿主先跑起来」 | **否**（D8）→ 走后端/worker；过渡可同进程工人线程（D40），非嵌窗 |
| 「能不能 UI 线程 DebugLoop」 | **否**（P-A6）；工人线程过渡可以（D40） |
| 「反汇做在 B 还是 A」 | **A**；B 只扫/表，跳转 A |
| 「扫的时候切去调试」 | 扫继续 + 底栏任务态（D16） |
| 「改值」 | 地址表归 B；可执行 patch 归 A/后 |
| 「这算复用还是自研」 | 查上表；仍不清 → 先标灰锚入账，禁止默藏 |

## 4. 待办方向

| 顺序 | 项 | 账本 |
|------|-----|------|
| 0 | 本文落地；索引 G3→有 | D32 / 33A |
| 1 | 锚定已编；D40 过渡落点已拍 | D33 · D40 |
| 2 | D42 拷贝策略已拍；开搞后拷 Titan+zydis 再写工人线程 | D42 · D41 |
| 3 | `磨合 传输` 后再迁外进程（终态） | D28 |
| 4 | 实现变动时回写本表行（D30） | D30 |
| — | 脚本/插件统一策略、驱动 | 后 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 初版：四块；总表覆盖附加/停住/反汇/扫/表/句柄/WC/脚本/驱动/传输；切开图 |
| 2026-12-12 | 现况挂钩 D33 锚定 + 会话契约坑账本 |
| 2026-12-12 | D39 双出口；D40 工人线程过渡入表 |
| 2026-12-12 | D42 vendor 拷贝；见 engine-vendor-copy.md |
