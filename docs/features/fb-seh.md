# FB-SEH · .pdata 常驻（N-14 子集）

> **功能块**。宿主：【NovusDbg】SEH 视图。  
> **状态**：码落地 · **编通/手测待用户通知**（2026-12-15 · R-361～R-368）。  
> **不做**：完整 SEH 链走栈、x86 `EXCEPTION_REGISTRATION`、独立模块选择器。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】SEH | Feature-set N-14；`buildSehRows` / RUNTIME_FUNCTION | **复刻子集** | 完整异常链、x86 SEH、任意模块点选 UI |

## 改后主路径

```mermaid
flowchart LR
  A[停住/刷新] --> B[tip=反汇行或CIP]
  B --> C[读模块 .pdata]
  C --> D[常驻列表]
  D --> E[双击 Begin 跟跳]
  D --> F[过滤/复制/导出]
```

## 完成定义（手测 · 待跑）

1. 调试左栏见 **SEH / .pdata（常驻）**。  
2. 停住或点「刷新SEH」→ 见 `#n 0xBegin .. 0xEnd`（或无 .pdata 明文）。  
3. 双击行 → 反汇跟 Begin。  
4. 过滤/复制/导出可用；未调试显示「未调试」。  
5. 工具菜单旧「SEH / .pdata」弹窗仍可用（不回归）。

## 加厚 · 跨度旁注（R-881～R-888 · 编通待手测）

`.pdata` 行尾 `sz=0x…`（End−Begin）；双击仍跟 Begin；完整异常链仍后。

## 加厚 · Dump选中（R-1021～R-1028 · 编通待手测）

SEH「Dump选中」开 MapDump 跟 Begin；与双击跟反汇不打架；完整异常链仍后。  
**写入本面，禁新微文。**

## 加厚 · 导出记路径（R-1121～R-1128 · 编通待手测）

SEH 导出 `sehExport/lastPath`；跟可见过滤；完整异常链仍后。  
**写入本面，禁新微文。**  
**写入本面，禁新微文。**

## 代码落点

| 层 | 路径 |
|----|------|
| 枚举 | `DebugBackendClient::buildSehRows` |
| 面板 | `DebugModePage::setupThrPanels` + `setSehPanelRows` / `applySehFilter` |
| 接线 | `MainWindow` sehPanel* · 停住同刷 · `sehBeginGotoRequested` |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-15 | R-361～R-368 码落地；编通待通知 |
