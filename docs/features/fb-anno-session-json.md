# FB-Meta · 会话库 JSON 导出/导入（N-20）

> **宿主对照**：【NovusDbg】用户库 JSON。关系=复刻子集。仍欠宿主=跨会话自动持久化/Favourites。  
> **状态**：JSON 进出 + 记住上次路径 · **编通待手测**（R-581～R-588 · R-781～R-788）。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】书签/标签库 | 面板 JSON 进出 + QSettings 路径 | 复刻子集 | 自动落盘、完整 GUI |

## 改后主路径

```mermaid
flowchart LR
  A[JSON导出] --> B[notes/labels/bookmarks/watches]
  C[JSON导入] --> D[分拣 notes vs labels]
  D --> E[刷新三面板]
  A --> F[QSettings lastPath]
  C --> F
```

## 手测

1. 有书签/标签 → JSON导出 → 文件可读；再次导出起点=上次路径。  
2. 改/清空会话后导入 → 面板恢复；导入也记路径。  
3. 坏 JSON → 诚实失败（不写坏路径）。  
4. 空路径回落 `novuslab-anno.json`。

## 加厚 · 工具进出同键（R-1471～R-1488 · 编通待手测）

工具「导出/导入注解 JSON」接同一 `annoJson/lastPath`（与面板）；自动持久化仍后。  
**写入本面，禁新微文。**
