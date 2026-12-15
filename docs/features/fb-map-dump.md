# FB-MapDump · Memory Map + Dump（N-08 / N-16）

> **功能块**（非 Dn 微切片）。宿主：【NovusDbg】Memory Map + Dump。  
> **状态**：手测通过（2026-12-14）；**2026-12-15** 常驻面板过滤/复制/导出/双击 Dump（编通待统一编译验证）。

## 对照

| | NovusDbg | NovusLab 本块 |
|--|----------|----------------|
| Map | 分区列表，可跟 Dump | 左栏常驻 `QListWidget` + 分栏工作台（VirtualQueryEx 子集） |
| Dump | 多类型 / 可写 / 多窗 | 工作台 hex 文本；调试中可写字节；256B 窗 |
| 联动 | 点分区 → Dump 跟跳 | 常驻双击/「Dump选中」→ 工作台；工作台内单击/双击/右键「在此 Dump」 |
| 呈现 | 停靠面板 | 常驻列表 + 分栏对话框工作台 |

**关系**：复刻子集。**仍欠宿主**：节名/属性编辑、多类型 Dump 窗、跟随寄存器多窗、完整 MemoryBrowser。

## 完成定义（手测）

1. 附加或调试后，视图菜单「Memory Map」打开 **左右分栏**（非先 Map 再弹第二层 Dump）。  
2. 单击/双击左栏分区 → 右栏 Dump 跳到该基址。  
3. 右键分区：在此 Dump / 复制基址。  
4. 地址框可手输跳转；调试中「CIP」回到指令指针；「Stack」入口打开同工作台并定位 CSP。  
5. 调试中「写字节…」仍可用并刷新右栏。  
6. 调试页常驻内存图：过滤 / 复制 / 导出；双击或「Dump选中」开工作台；不可读址有明文提示。

## 入口

| 入口 | 行为 |
|------|------|
| 调试页 · 内存图常驻 | 过滤/复制/导出/双击 Dump |
| 视图 · Memory Map | `showMapDumpWorkspace(0)`（CIP 或首区） |
| 视图 · Dump | 可先问址，再开工作台 |
| 视图 · Stack | 工作台定位 CSP |

## 代码落点

| 层 | 路径 |
|----|------|
| 常驻面板 | `DebugModePage::setupMemPanel` |
| UI 工作台 | `MainWindow::showMapDumpWorkspace` |
| 后端 | `DebugBackendClient::buildMemoryMapRows` / `buildMemoryDump`；附加态 `AddressTableClient` |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-14 | 功能块开搞：嵌套对话框 → 分栏联动工作台 |
| 2026-12-15 | 常驻面板过滤/复制/导出/双击 Dump + 不可读试读提示 |
