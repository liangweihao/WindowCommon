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

## 开搞 · 2026-12-17（G-TBL-GO · 待你编译）

地址表标题下有 **跟表行**；表右键 **反汇编** 同效。选中一行，切顶栏 **调试** Tab，反汇钉有效址（◇），底栏写「结论：地址表跟到反汇」。没选中，或选中的是组头，写「请先选中表行」。有效地址是 0，写「这一行没有地址」。还没进入调试，写「请先进入调试」。Dump 此址仍是原来的十六进制窗。

- 2026-12-22：补 `applyDisasmView(..., addr)` + `modeBar_` 切调试。

```mermaid
flowchart LR
  A[选中地址表行] --> B[跟表行]
  B --> C{有有效地址且在调试?}
  C -->|无| D[底栏拒绝]
  C -->|有| E[调试页反汇跟到该址]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 表行只能 Dump 或改备注 | 点「跟表行」 |
| 主路径 | 要手抄有效地址再去调试页 | 直接切过去并打开反汇 |
| 失败 | 无这颗按钮 | 没选中、组头、没有地址、或未调试就拒绝 |

Dump 此址、设备注不改。分组树 GUI 仍欠。

**写入本面，禁新微文。**

## 开搞 · 2026-12-17（G-TBL-DEL · 待你编译）

地址表里选中一行，点原来的 **删除**。这一行从表里消失，底栏写「结论：已删除这行」。没选中，或选中的是组头，写「请先选中表行」，表不动。这一行已经不在表里，写「这一行已经不在」。**跟表行** 不改。

```mermaid
flowchart LR
  A[点删除] --> B{选中的是表行?}
  B -->|否| C[底栏拒绝]
  B -->|是| D[删掉这一行]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 删除键在，但没选中时没反应 | 点「删除」会说话 |
| 主路径 | 选中行能删，失败看不出来 | 删掉后底栏写结论 |
| 失败 | 组头或没选中是静默 | 底栏写请先选中表行 |

跟表行、Dump 此址不改。分组树 GUI 仍欠。

**写入本面，禁新微文。**

## 开搞 · 2026-12-17（G-TBL-DESC · 待你编译）

地址表里选中一行，点 **复制描述**。剪贴板只有这一行「」里面的描述，地址和数值不带上。底栏写「结论：已复制表行描述」。没选中，或选中的是组头、空表，写「请先选中表行」。这一行没有「」描述，写「这一行没有描述」。**跟表行** 仍跟地址。**删除** 仍删这一行。

```mermaid
flowchart LR
  A[选中一条表行] --> B[复制描述]
  B --> C{「」里有描述?}
  C -->|无| D[底栏拒绝]
  C -->|有| E[剪贴板只有描述]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 描述混在整行里 | 点「复制描述」 |
| 主路径 | 要自己抠引号里的字 | 剪贴板只剩描述 |
| 失败 | 无这颗按钮 | 没选中或没有描述就拒绝 |

跟表行、删除不改。分组树 GUI 仍欠。

**写入本面，禁新微文。**

## 开搞 · 2026-12-18（G-UX-TABLE-LOG · 待你编译）

磨合确认 A（地址表常用日志）：删冻/未冻、再加入、反转冻结、全折/全展、清分组/备注、删无备注/无分组、统计、粘贴备注/分组、复制冻/未冻/全表址等底栏不写 AddressTable：/D★。扫描结果计数同。复合指针筛选与导出墙仍后。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】地址表批处理 | `AddressTableClient` + `MainWindow` 常用连接 | **有意差异**：源端人话 | CE 分组树全集 |

手测：删冻行 / 统计 / 复制全部表址 / 扫描结果统计后底栏不见 D111/D122/D126/D136。

**写入本面，禁新微文。**

## 开搞 · 2026-12-18（G-UX-DESC-HINT · 待你编译）

磨合确认 A（备注/指针主项提示）：设备注、粘贴备注、清全部备注、复制有/无备注址、删无备注行、复制有/无分组址、挂子项、指针基、指针跟随 — 悬停不写 D92/D93/D96/D118…。复合导出墙仍后。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】备注/指针主项 | `ScanModePage` 地址表菜单主项 | **有意差异**：悬停人话 | CE 分组树全集 |

手测：悬停「设备注」「粘贴备注」「挂子项」「指针基」不见 D★。

**写入本面，禁新微文。**

## 开搞 · 2026-12-18（G-UX-TABLE-PATH · 编通待手测）

磨合确认 A（地址表首路径日志）：加入 / 清空 / 刷新 / 写入 / 冻·解 / 全冻·全解 / 挂子项 / 指针入表·跟随、空表拒绝、存盘/加载，底栏不写「AddressTable：」。清空扫描结果写「已清空扫描结果」。复合筛选成功句顺带去前缀与账本号。导出 .CT/文本与 D255+ 指针标记墙仍后。

```mermaid
flowchart LR
  A[入表/冻/刷] --> B[底栏人话]
  B --> C[无 AddressTable 前缀]
  D[空表操作] --> E[拒绝句人话]
```

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】地址表主操作 | `AddressTableClient` 首路径 + `MainWindow` 空表拒绝 | **有意差异**：源端人话 | CE 分组树 · 导出墙 |

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 顶栏地址表 / 表行冻写 | 同 |
| 主路径 | 底栏「AddressTable：加入…」 | 「加入…」 |
| 可见面 | 清空扫描「扫描：已清空结果」 | 「已清空扫描结果」 |

手测：

1. 扫结果双击入表 → 底栏「加入 …」，不见 AddressTable  
2. 冻/解一行 → 底栏不见前缀  
3. 空表点清空 → 「已空，无需清空」  
4. 清空扫描结果 → 「已清空扫描结果」  

**写入本面，禁新微文。**

## 开搞 · 2026-12-18（G-TBL-TREE · 手测 OK）

选中表行点「设分组」，底栏「结论：已设分组」，上面出现组头。点组头就折叠或展开。组头上改值或跟表行写「请先选中表行」。没有分组的行仍平铺。不做拖拽重排。

```mermaid
flowchart LR
  row[选中表行] --> set[设分组]
  set --> head[组头]
  head --> fold[点一下折叠或展开]
  head --> no[改值或跟表行：请先选中表行]
```

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】地址表 | 分组折叠 | 复刻子集 | 拖拽重排 |

手测：表里有一行，设分组后看见组头，点一下行藏起来，再点出来。选中组头点「改值写入」或「跟表行」，底栏是「请先选中表行」。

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
| 2026-12-18 | G-UX-TABLE-LOG：常用批处理底栏人话 |
| 2026-12-18 | G-UX-DESC-HINT：备注/子项/指针主项悬停人话 |
| 2026-12-18 | G-UX-TABLE-PATH：首路径底栏去 AddressTable： |
| 2026-12-18 | G-UX-EXPORT-PATH：常用表导出成功句去 AddressTable： |
| 2026-12-18 | G-TBL-TREE：地址表分组可折叠；组头不能当值行改。手测 OK |

## 并回微文（2026-12-19 · doc §7）

> 下列薄 fb-* 已并入本面并删除独立文件。旧链请改指本文件。

- **fb-table-refresh-values.md**
