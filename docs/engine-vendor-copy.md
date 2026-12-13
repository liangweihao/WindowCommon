# NovusLab · 引擎 vendor 拷贝策略（D42）

> **拍板**：前期 **拷贝** Titan/Zydis（等本刀所需）进 WindowCommon，**不**外指改 NovusDbg 原树。  
> **理由（用户）**：外指易误伤原功能；改原模块还要全仓适配 = 大量工作；拷贝后隔离试验，**发现的 bug 再 fix 回原仓最好**。  
> 父：D40 · D41 · 链库磨合 51L4  
> 对照源：`D:\code\NovusDbg` · `src/third_party/TitanEngine` · `src/zydis_wrapper`

## 1. 现况

| 项 | 事实 |
|----|------|
| NovusLab | **已链** vendor Titan/Zydis（D44 编通 · D50 接壳手测 OK） |
| 策略 | **D42 = vendor 拷贝**（非 NOVUSDBG_ROOT 外指） |
| 开搞分刀 | **D44 / 53B**：先拷贝 + **编通**；**不**接 UI / 会话 / DebugBackend |
| 编通结果 | **已过**（2026-12-12）：`NvEngine.dll` + `zydis_wrapper.lib` + `nl_engine_smoke` Release |
| 终态 | 仍可迁外进程后端（D21）；拷贝≠放弃 D21 |

## 2. 流程说明（改后）

```text
从 NovusDbg 按清单拷贝所需源/构建片段
  → 落入 WindowCommon 约定目录（见 §3）
  → NovusLab 只链拷贝树
  → 调试/修 bug 在拷贝树上改
  → 确认是引擎真 bug 时：整理最小补丁 → 回馈 NovusDbg（优先）
禁止：为省事直接改 NovusDbg 主树当 NovusLab 试验场
禁止：把「拷了」写成「已经对齐宿主全集」
```

## 3. 拷贝范围（D44 编通刀 · 最小够用）

| 拷 | 源（NovusDbg） | 落点（D44 草案 · 待拍） | 用途 |
|----|----------------|-------------------------|------|
| TitanEngine | `src/third_party/TitanEngine`（自含 distorm/scylla 等，整目录拷） | `WindowCommon/third_party/novus_engine/TitanEngine` | Attach/DebugLoop/Detach/Stop |
| zydis_wrapper | `src/zydis_wrapper`（含内嵌 Zydis） | `WindowCommon/third_party/novus_engine/zydis_wrapper` | IP 反汇（D41 后刀） |
| 钉版 | 源 commit | `WindowCommon/third_party/novus_engine/VENDOR_SOURCE.txt` | 可回溯 |
| 头锚 | 以 TitanEngine 树内头为准；若需 `dbg/TitanEngine.h` 另记 | 编不通再增量 | API 签名 |

**本刀不拷**：Novus `gui`、整棵 `dbg`、插件、脚本引擎、完整 x64dbg 壳。  
**本刀不接**：`NovusLab` 主程序 UI、`SessionPhase`、`DebugBackendClient` Titan 调用。

> 开拷时若缺传递依赖，**按编译错误增量补拷**，并回写本表；禁止默默扩成「半个 Novus」。

### 3.1 「编通」验收（D44）

| 过 | 不过 |
|----|------|
| `TitanEngine` + `zydis_wrapper` 目标在 WC 树内 **Release 编过** | 只拷了文件未进 CMake |
| 可选：`nl_engine_smoke` 小目标 **仅** `#include` + link 两库，证明符号可用 | 把引擎链进 `NovusLab.exe` 并改调试页（那是下一刀） |
| `VENDOR_SOURCE.txt` 写明 NovusDbg commit/路径/日期 | 无出处钉版 |

## 4. 与原仓关系

| 规则 | 说明 |
|------|------|
| 隔离 | NovusLab 日常改动只碰拷贝树 + 壳 |
| 回馈 | 引擎/Zydis 真 bug → 最小 diff 回 NovusDbg；不把产品壳改动塞回宿主 |
| 版本钉 | 拷贝时记 **源 commit / 日期**（本文件校准表或 `VENDOR_SOURCE.txt`） |
| 漂移 | 接受短期双份；定期可对 diff，不强制每刀同步 |

## 5. 待办方向

| 顺序 | 项 |
|------|-----|
| 0 | 本文 + D42 |
| 1 | D44 拷贝+编通 → **已过** |
| 2 | 接壳 → **D50 手测 OK**（[debug-shell-wire.md](debug-shell-wire.md)） |
| 3 | 加厚：StepOver / 断点；引擎 bug 回馈原仓 |
| — | 外指/submodule **parked** |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D42：用户确认前期 copy；隔离试验；bug fix 回原仓优先 |
| 2026-12-12 | D44/53B：分刀只编通；落点 `third_party/novus_engine/` 草案 |
| 2026-12-12 | 54A 执行：拷贝+CMake+smoke Release 过；壳未接引擎 |
