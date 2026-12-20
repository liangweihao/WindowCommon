# 【自有】本机 Mesh · 算力 API + Vault（指针）

> **SSOT 不在本仓。** 宿主脚本 / gist 同步 / 一键启动在 **`d:\code\mesh-node-runtime`**。  
> 误放纠正（2026-12-19）：曾短暂落在 `WindowCommon/scripts/start-mesh-host.ps1`，已迁走。

| 项 | 位置 |
|----|------|
| 启动 LLM 宿主 | `mesh-node-runtime\scripts\start-llm-host.ps1` |
| `:8080` path 网关 | `mesh-node-runtime\scripts\gateway8080.py` · `/` `/hub` `/ollama` `/node` `/go/*` |
| 启动 mesh-node（9700） | `mesh-node-runtime\start.ps1` |
| Host gist 同步 | `mesh-node-runtime\scripts\sync-host-gist.ps1` |
| 统一 Gist | https://gist.github.com/liangweihao/9c451f5315e8ad3df19b38e0c143be63 |
| 仓说明 | `mesh-node-runtime\README.md` |

## 拍板摘要

- 强机：`DESKTOP-KVJQ1F7`
- Vault：`F:\mesh-vault`（Syncthing）
- 权重：`F:\ollama-models`（不同步）
- ★ **默认槽位**（不是「全世界只有这两个」）：要准 `deepseek-r1:8b`；要快 `llama3.2:3b`；中文日常另可 `qwen2.5:7b`

## 端侧推荐池（2026-12-21 · 不止默认俩）

默认俩只是**启动省事**；同显存档还有一堆常上榜/好用的。按槽位选，不必全装。

| 槽 | 默认真身 | 同档可换（Ollama 名示意 · 以库内为准） | 何时换 |
|----|----------|----------------------------------------|--------|
| **快 · ≤4B** | `llama3.2:3b` | `qwen2.5:3b` · `phi4-mini` · `gemma2:2b` · `smollm2` | 中文短答偏 Qwen；极速占位偏更小 |
| **准 · ~7–9B** | `deepseek-r1:8b` | `qwen2.5:7b` / `qwen2.5-coder:7b` · `llama3.1:8b` · `mistral:7b` · `gemma2:9b` | 中文/工具偏 Qwen；代码解释偏 coder；综合英文偏 Llama3.1 |
| **更准 · 14B+**（强机） | （未钉默认） | `qwen2.5:14b` · `deepseek-r1:14b` · `qwen2.5-coder:14b` · `llama3.1:70b`（显存够才上） | 准槽不够用、VRAM≥12–24GB 再开 |
| **专用** | — | 代码：`qwen2.5-coder:*` · 推理链：`deepseek-r1:*` · 多模态看图：另挂 vision 变体 | 场景槽（G-EDGE-LLM）按任务换，不跟聊天默认绑死 |

**认**：榜单会变；以本机「延迟 + 中文 + 工具调用」手感为准，不追单一 Arena 分。  
**不认**：默认俩 = 唯一优秀；上 70B 当端侧日常默认。

## 叠 · 端侧主场（2026-12-21）

大模型可压到上一代体量进端侧；再按场景动态装块 → **日常推理主场偏端侧**。本机 Ollama **分档（快/准）** 已是压缩阶梯雏形；**槽内可换真身**见上表。  
与 NovusLab 皮核/MCP 的接法见 [skin-core-multiclient.md](skin-core-multiclient.md) §6c · 挂起项 `G-EDGE-LLM`（场景槽动态选档；勿塞进 DebugLoop）。

## 对照表

| 宿主 | 取块 | 关系 | 仍欠 |
|------|------|------|------|
| 【自有】mesh-node-runtime | Ollama / Open WebUI / Vault / gist | 本仓仅留指针，避免 NovusLab 文档散落 | 弱机 Syncthing 手测配对；G-EDGE-LLM 场景槽 |
