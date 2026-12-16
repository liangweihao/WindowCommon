# FB-BP-Suite · 断点主路径套件（N-27）

> **功能块**（非 Dn 微切片）。宿主：【NovusDbg】断点面。  
> **状态**：**手测通过**（2026-12-14）。

## 对照

| | NovusDbg | NovusLab 本块 |
|--|----------|----------------|
| Soft / HW / Mem | 主工具条 + 对话框 | **顶栏「断点」菜单上段** + **反汇/断点列表右键** |
| 条件 | 属性对话框 | 菜单「设条件…」/ 断点行右键 |
| 删/清 | 快捷键/菜单 | 菜单 + 右键 |
| 跳转 | 跟跳到反汇 | 顶栏「调试」 |
| 按址复制/导出螺旋 | — | 断点菜单 **更多（归档）** |

## 改后主路径（F2）

`mermaid
flowchart LR
  A[进入调试] --> B[顶栏断点菜单]
  B --> C[Soft/HW/Mem/条件]
  A --> D[反汇或断点列表右键]
  D --> C
  C --> E[断点列表更新]
  B --> F[更多归档]
`

页内无断点命令墙；未调试时菜单项灰。

## 完成定义（手测）

1. 调试页左栏**无**断点命令按钮墙（列表+过滤可留）。  
2. 顶栏「断点」上段可点 Soft@行 / Soft@CIP / HW / Mem / 设条件 / 删 / 清空。  
3. 反汇右键：下 Soft / HW；断点行右键：删 / 设条件 / 清空。  
4. 归档复制导出在「更多（归档）」，不与核心平铺。  
5. 未调试时断点菜单项灰。

**不过**：N-27 全集（日志断点 UI、命中计数面板、分组树等）标仍欠。

## 加厚 · 条件红字（R-681～R-688 · 编通待手测）

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】条件断点红字 | `[条件]` 琥珀 / `[条件错]` 红 + `[禁用]` 灰优先 | 复刻子集 | 分组树、日志断点 UI |

## 加厚 · 命中结论带条件（R-791～R-798 · 编通待手测）

命中进闸时底栏 `结论：…命中 @ 0x… · 条件 expr`（有则）；无条件只报址；Soft/HW/Mem 同行。  
**写入本面，禁新微文。**

## 加厚 · 清 hits 选中（R-851～R-858 · 编通待手测）

「清 hits」对选中 Soft/HW/Mem；闸停可写；结论计数；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 仅有 hits 过滤（R-921～R-928 · 编通待手测）

断点列表「仅有 hits」勾选；与仅有条件等 AND；默认关；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 仅禁用过滤（R-981～R-988 · 编通待手测）

断点列表「仅禁用」勾选；与仅有条件/hits 等 AND；默认关；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 仅启用过滤（R-1061～R-1068 · 编通待手测）

断点列表「仅启用」勾选（排除 `[禁用]`）；与其它勾选 AND；默认关；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 仅条件错过滤（R-1191～R-1198 · 编通待手测）

断点列表「仅条件错」勾选（`[条件错]`）；与其它勾选 AND；默认关；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 断点导出记路径（R-1231～R-1238 · 编通待手测）

断点列表导出 `bpsExport/lastPath`；导出全量用户断点（不跟过滤勾选）；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 条件导入 + Soft/HW/Mem 导出记路径（R-1551～R-1608 · 编通待手测）

`bpCondImport` · `bpsSoftExport` · `bpsHwExport` · `bpsMemExport`；与全量 `bpsExport` 分家；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · 无/有条件导出 + 工具同键（R-1651～R-1678 · 编通待手测）

`bpsUncondExport` · `bpsCondExport`（工具「导出条件」同键）；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Soft/HW/Mem 有无条件行 + Soft 址导出记路径（R-1701～R-1768 · 编通待手测）

`bpsSoftCondExport` · `bpsSoftUncondExport` · `bpsHwCondExport` · `bpsHwUncondExport` · `bpsMemCondExport` · `bpsMemUncondExport` · `bpsSoftAddrsExport`；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · HW/Mem 全量址 + Soft/HW/Mem 有无条件址导出记路径（R-1771～R-1848 · 编通待手测）

`bpsHwAddrsExport` · `bpsMemAddrsExport` · `bpsSoftUncondAddrsExport` · `bpsHwUncondAddrsExport` · `bpsMemUncondAddrsExport` · `bpsSoftCondAddrsExport` · `bpsHwCondAddrsExport` · `bpsMemCondAddrsExport`；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Soft/HW/Mem 条件·条件带址·Soft/HW 有址行导出记路径（R-1851～R-1928 · 编通待手测）

`bpsSoftConditionsExport` · `bpsHwConditionsExport` · `bpsMemConditionsExport` · `bpsSoftCondAddrPairsExport` · `bpsHwCondAddrPairsExport` · `bpsMemCondAddrPairsExport` · `bpsSoftWithAddrExport` · `bpsHwWithAddrExport`；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Mem 有址 + Soft/HW/Mem 无址行导出记路径（R-1931～R-1968 · 编通待手测）

`bpsMemWithAddrExport` · `bpsSoftNoAddrExport` · `bpsHwNoAddrExport` · `bpsMemNoAddrExport`；日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Soft/HW/Mem 按址行·址 + HW-W/Mem-R 按址行导出记路径（R-2171～R-2248 · 编通待手测）

`bpsSoftByMultiExport` · `bpsHwByMultiExport` · `bpsMemByMultiExport` · `bpsSoftAddrsByMultiExport` · `bpsHwAddrsByMultiExport` · `bpsMemAddrsByMultiExport` · `bpsHwWByMultiExport` · `bpsMemRByMultiExport`；Mem-X / 日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Mem-X + Soft/HW/Mem 有无条件按址 + HW-W 有条件按址导出记路径（R-2251～R-2328 · 编通待手测）

`bpsMemXByMultiExport` · `bpsSoftCondByMultiExport` · `bpsHwCondByMultiExport` · `bpsMemCondByMultiExport` · `bpsSoftUncondByMultiExport` · `bpsHwUncondByMultiExport` · `bpsMemUncondByMultiExport` · `bpsHwWCondByMultiExport`；Mem-R/Mem-X 条件按址 / 日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Mem-R/Mem-X 有条件按址 + Soft/HW/Mem 有无条件址按址导出记路径（R-2331～R-2408 · 编通待手测）

`bpsMemRCondByMultiExport` · `bpsMemXCondByMultiExport` · `bpsSoftCondAddrsByMultiExport` · `bpsHwCondAddrsByMultiExport` · `bpsMemCondAddrsByMultiExport` · `bpsSoftUncondAddrsByMultiExport` · `bpsHwUncondAddrsByMultiExport` · `bpsMemUncondAddrsByMultiExport`；条件行对按址 / 日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Soft/HW/Mem/HW-W/Mem-R/Mem-X 有条件行对 + Soft/HW 无条件行对按址导出记路径（R-2411～R-2488 · 编通待手测）

`bpsSoftCondPairsByMultiExport` · `bpsHwCondPairsByMultiExport` · `bpsMemCondPairsByMultiExport` · `bpsHwWCondPairsByMultiExport` · `bpsMemRCondPairsByMultiExport` · `bpsMemXCondPairsByMultiExport` · `bpsSoftUncondPairsByMultiExport` · `bpsHwUncondPairsByMultiExport`；Mem 无条件行对按址 / 日志断点面板仍后。  
**写入本面，禁新微文。**

## 加厚 · Mem 无条件行对 + HW-W/Mem-R/Mem-X 无条件址·行对按址导出记路径（R-2491～R-2558 · 编通待手测）

`bpsMemUncondPairsByMultiExport` · `bpsHwWUncondAddrsByMultiExport` · `bpsMemRUncondAddrsByMultiExport` · `bpsMemXUncondAddrsByMultiExport` · `bpsHwWUncondPairsByMultiExport` · `bpsMemRUncondPairsByMultiExport` · `bpsMemXUncondPairsByMultiExport`；ByMulti 导出路径螺旋收口 / 日志断点面板仍后。  
**写入本面，禁新微文。**

## 开搞 · 2026-12-16（G-BP-LOG · 编通待手测）

菜单「日志@行」或反汇右键「下日志断点」→ 列表 `Log · 0x… [日志]` → 命中写底栏且不闸停 → 选中行下显示命中次数。未调试时按钮灰。删选中 / 清空全部带走。清空 Soft 不删日志行。

```mermaid
flowchart LR
  A[调试中] --> B[日志@行或右键]
  B --> C[列表带日志]
  C --> D[命中写底栏]
  D --> E[不闸停]
  C --> F[选中见次数]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 只能下会闸停的 Soft | 菜单和反汇右键可下日志断点；未调试为灰 |
| 主路径 | 命中进停闸 | 命中只写底栏并记次数 |
| 可见面 | 列表无日志行 | `[日志]` 行，选中下有命中次数 |

仍欠：模板库、独立图表、分组树。排序勾选 / 分组名 / HW-W 启停仍挂起。

**写入本面，禁新微文。**

## 开搞 · 2026-12-16（G-BP-MSG · 编通待手测）

选中 `[日志]` 行，点「写留言…」（断点列表右键同名）。留空确认后，命中仍是原来的默认行。写了话之后，列表出现短预览，再命中时底栏带这句话和次数。未调试时按钮灰。选中 Soft 会拒绝。删选中和清空全部把这句话一起带走。

```mermaid
flowchart LR
  A[选中日志行] --> B[写留言]
  B --> C[列表短预览]
  C --> D[命中底栏带这句话和次数]
  B --> E[留空则默认行]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 日志断点只有命中次数 | 断点条和右键可写一句话；未调试为灰 |
| 主路径 | 命中固定写默认行 | 有留言时底栏用这句话，并仍带次数 |
| 可见面 | 行上只有 `[日志]` | 行上多一段短预览；空句不出现预览 |

仍欠：模板库、独立图表、分组树。排序勾选 / 分组名 / HW-W 启停仍挂起。

**写入本面，禁新微文。**

## 代码落点

| 层 | 路径 |
|----|------|
| 命令汇（隐藏） | DebugModePage pSuiteBar_ / hiddenChromeHost_ |
| 顶栏 + 右键 | populateTopMenus · setupObjectContextMenus |
| enable | setBreakpointUiEnabled → suite QPushButton*（菜单 aboutToShow 同步） |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | 功能块开搞：主路径可见 + 螺旋归档 |
| 2026-12-14 | 改口 FB-Chrome：顶栏+右键+P2 运行条；禁页内命令墙 |
| 2026-12-14 | 执行下个待办：CPU 手测通过后队首=本块；无新码；落盘 F2 + 手测清单 |
| 2026-12-14 | 用户口令：手测通过（FB-BP-Suite） |
| 2026-12-15 | R-041/044/046/048/049：就地编辑 · 批量条件 · Soft/HW/Mem Tab · 条件导入 · hits=N（待统一编译） |
