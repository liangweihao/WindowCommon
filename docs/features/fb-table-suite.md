# FB-Table-Suite · 地址表主路径套件（F-05/06）

> **功能块**。宿主：【ForgeLab】地址表。  
> **状态**：**手测通过**（2026-12-14）。

## 对照

| | ForgeLab | NovusLab 本块 |
|--|----------|----------------|
| 全冻/解 | 主操作 | 顶栏「地址表」上段 + 表行右键 |
| 清空 / 存盘 | 常用 | 顶栏「地址表」上段 |
| 分组/备注/指针/导出螺旋 | 多菜单 | **更多（归档）** |
| 过滤复选 | 页内墙 | **表过滤…** 对话框（腾高度） |

## 改后主路径（F2）

`mermaid
flowchart LR
  A[扫到结果] --> B[双击或右键入表]
  B --> C[地址表列表]
  C --> D[顶栏地址表菜单]
  D --> E[全冻/存盘/清空]
  C --> F[表行右键写值冻删]
  D --> G[表过滤对话框]
`

## 完成定义（手测）

1. 扫描页无命令按钮墙；结果/表列表为主。  
2. 顶栏「扫描」可点开始/再次/指针/AOB/字符串；「地址表」可点全冻/存盘/清空。  
3. 结果右键：入表/复制；表行右键：写值/冻/删。  
4. 归档项在「更多」；过滤复选不占右栏。

## 代码落点

| 层 | 路径 |
|----|------|
| 命令汇 | ScanModePage 	ableSuiteBar_ → hiddenChrome |
| 顶栏 | populateTopMenus「地址表」 |
| 过滤 | 	ableFilterHost_ 对话框 |

## 加厚 · 地址表文本导出记路径（R-1361～R-1368 · 编通待手测）

地址表文本导出 `tableTextExport/lastPath`；与扫描结果键分家；CT 文本双写仍后。  
**写入本面，禁新微文。**

## 加厚 · 冻/未冻/备注/分组导出 + 存盘记路径（R-1391～R-1438 · 编通待手测）

`frozenExport` / `unfrozenExport` / `describedExport` / `groupedExport` / `tableSave`（加载同键）；分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 工具冻行导出同键（R-1511～R-1518 · 编通待手测）

工具「导出冻行」接同一 `frozenExport/lastPath`；CT 冻态双写仍后。  
**写入本面，禁新微文。**

## 加厚 · 组合导出记路径（R-1611～R-1648 · R-1681～R-1698 · 编通待手测）

`undescribedExport` · `groupedDescribedExport` · `groupedUndescribedExport` · `ungroupedExport` · `ungroupedDescribedExport` · `ungroupedUndescribedExport`；分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 指针组合行导出记路径（R-1971～R-2008 · 编通待手测）

`groupedPointerExport` · `ungroupedPointerExport` · `describedPointerExport` · `frozenPointerExport`；未冻有指针 / 分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 未冻指针 + 冻/未冻组合导出记路径（R-2011～R-2088 · 编通待手测）

`unfrozenPointerExport` · `frozenGroupedExport` · `frozenDescribedExport` · `unfrozenGroupedExport` · `unfrozenDescribedExport` · `unfrozenUngroupedExport` · `frozenUngroupedExport` · `unfrozenUndescribedExport`；冻无备注 / 分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 冻无备注 + 无指针组合 + 无备注有指针导出记路径（R-2091～R-2168 · 编通待手测）

`frozenUndescribedExport` · `unfrozenNonPointerExport` · `frozenNonPointerExport` · `describedNonPointerExport` · `undescribedNonPointerExport` · `ungroupedNonPointerExport` · `groupedNonPointerExport` · `undescribedPointerExport`；*Only 址变体 / 分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 冻备注/组/指针行·址变体导出记路径（R-2561～R-2638 · 编通待手测）

`frozenDescribedRows2Export` · `frozenGroupedAddrs2Export` · `frozenUngroupedRows2Export` · `frozenUndescribedAddrs2Export` · `frozenPointerRows2Export` · `frozenGroupedRows2Export` · `frozenDescribedAddrs2Export` · `frozenGroupedAddrs3Export`；更多 *Only 变体 / 分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 冻备注行3/指针组合 + 冻·组·备注·指针·冻组行导出记路径（R-2641～R-2718 · 编通待手测）

`frozenDescribedRows3Export` · `pointerGroupedRowsExport` · `pointerDescribedAddrsExport` · `frozenRowsNl589Export` · `groupedRowsNl591Export` · `describedRowsNl593Export` · `pointerRowsNl595Export` · `frozenGroupedRowsNl597Export`；更多 *Only 变体 / 分组树 GUI 仍后。  
**写入本面，禁新微文。**

## 加厚 · 剩余 101 处 novuslab-* 导出一次性记路径（R-2721～R-3728 · 编通待手测）

用户点名一次性执行。按默认文件名生成 `table*Export/lastPath`（如 `tableD599AddrsExport` · `tableNonpointerExport` · `tablePtrDescAddrsExport` …）；MainWindow 内裸 `novuslab-*` Save 对话框已清零；分组树 GUI / `defName` 辅助通道仍后。  
**写入本面，禁新微文。**

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | 主路径条 + 归档；螺旋不再加厚 |
| 2026-12-14 | FB-Chrome：顶栏+右键；过滤进对话框 |
| 2026-12-14 | 执行下个待办：CPU 加厚手测通过后队首=本块；无新码；落盘 F2 |
| 2026-12-14 | 用户口令：手测通过（FB-Table-Suite） |
| 2026-12-15 | 地址表文本导出记路径 R-1361～R-1368 · 编通待手测 |
| 2026-12-15 | 无组无备注导出记路径 R-1691～R-1698 · 编通待手测 |
| 2026-12-15 | 指针组合行导出记路径 R-1971～R-2008 · 编通待手测 |
| 2026-12-15 | 未冻指针+冻/未冻组合导出 R-2011～R-2088 · 编通待手测 |
| 2026-12-15 | 冻无备注+无指针组合+无备注有指针 R-2091～R-2168 · 编通待手测 |
| 2026-12-16 | 冻备注/组/指针行·址变体 R-2561～R-2638 · 编通待手测 |
| 2026-12-16 | 冻备注行3/指针组合+单维行导出 R-2641～R-2718 · 编通待手测 |
| 2026-12-16 | 剩余 101 处 novuslab-* 导出一次性记路径 R-2721～R-3728 · 编通待手测 |
