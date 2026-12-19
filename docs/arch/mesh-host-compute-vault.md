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
- ★ 实用默认要准：`deepseek-r1:8b`；要快：`llama3.2:3b`；中文日常：`qwen2.5:7b`

## 对照表

| 宿主 | 取块 | 关系 | 仍欠 |
|------|------|------|------|
| 【自有】mesh-node-runtime | Ollama / Open WebUI / Vault / gist | 本仓仅留指针，避免 NovusLab 文档散落 | 弱机 Syncthing 手测配对 |
