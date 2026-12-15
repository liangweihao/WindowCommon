# FB-MapDump · Memory Map + Dump（N-08 / N-16）

> **大能力面**（聚合文档 · 禁再拆薄刀文）。宿主：【NovusDbg】Memory Map + Dump。  
> **状态**：手测通过（2026-12-14 主路径）；**2026-12-15** 常驻过滤/节名/改保护/ASCII 旁注等加厚 · 编通待统一编译验证。  
> **覆盖加厚**：保护勾选过滤 · 节名列 · 改选中区保护（R-541～ · R-621～ · R-661～）· Dump ASCII 旁注见摘要链路，细节勿另开微文。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】Map/Dump | 常驻图 + 工作台 + 保护过滤/节名/改保护 | 复刻子集 | 完整浏览器、多类型 Dump 窗、跟随寄存器多窗 |

| | NovusDbg | NovusLab 本块 |
|--|----------|----------------|
| Map | 分区列表，可跟 Dump | 左栏常驻 + 分栏工作台（VirtualQueryEx 子集） |
| 保护 | 过滤 / 改 PAGE_* | 勾选过滤 +「改保护」菜单 R/RW/RX/RWX |
| 节名 | 列 | 行尾节名，参与子串过滤 |
| Dump | 多类型 / 可写 / 多窗 | 工作台 hex；调试中可写；ASCII 串旁注 |

## 改后主路径

```mermaid
flowchart LR
  A[刷新内存图] --> B[过滤/保护勾选/节名]
  B --> C[双击/Dump选中]
  C --> D[MapDump工作台]
  B --> E[改保护]
  E --> F[VirtualProtectEx+刷新]
```

## 完成定义（手测）

1. 视图「Memory Map」左右分栏；单击分区 → Dump 跟跳。  
2. 常驻图：过滤 / 复制 / 导出；双击或「Dump选中」开工作台。  
3. 保护勾选收窄；节名可见且可滤 `.text`。  
4. 闸停「改保护」→ 列更新；拒写明文 ACCESS_DENIED。  
5. 调试中「写字节…」仍可用。

## 入口 / 落点

| 入口 | 行为 |
|------|------|
| 调试页 · 内存图常驻 | 过滤/节名/改保护/复制/导出/双击 Dump |
| 视图 · Memory Map / Dump / Stack | `showMapDumpWorkspace` |

| 层 | 路径 |
|----|------|
| 常驻面板 | `DebugModePage::setupMemPanel` |
| 后端 | `buildMemoryMapRows` / `changeMemoryProtect` / `buildMemoryDump` |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-14 | 分栏联动工作台 |
| 2026-12-15 | 常驻过滤/导出/双击 Dump |
| 2026-12-15 | **聚合**：保护过滤·节名·改保护并入本文；删微文件 |
