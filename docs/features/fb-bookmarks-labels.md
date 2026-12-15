# FB-Bookmarks-Labels · 会话书签/标签常驻（N-20 子集）

> **宿主**：【NovusDbg】用户库标签/书签。  
> **状态**：码落地 · 编通/手测待通知（2026-12-15 · R-401～R-408）。  
> **不做**：自动持久化、Favourites 外工具（手动 JSON 见 [fb-anno-session-json.md](fb-anno-session-json.md)）。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】书签/标签 | N-20；`sessionBookmark*` / `sessionLabel*` | **复刻子集** | 持久化用户库、完整 GUI |

## 改后主路径

```mermaid
flowchart LR
  A[切换书签/标当前行] --> B[会话表]
  B --> C[常驻列表]
  C --> D[双击跟跳]
  C --> E[过滤/复制/导出]
```

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-15 | R-401～R-408 落地；旧对话框仍保留 |
