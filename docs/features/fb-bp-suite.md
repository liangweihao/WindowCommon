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

## 开搞 · 2026-12-16（G-BP-REUSE · 编通待手测）

选中已有留言的 `[日志]` 行，点「记下这句话」。再选中另一条 `[日志]` 行，点「套用记下的话」。这条再命中时，底栏用记下的话，并带它自己的次数。还没记下就套用，底栏拒绝。选中的不是日志断点，也拒绝。未调试时两个按钮是灰的。改其中一条的留言不会改另一条，也不会改已经记下的那句。删掉来源行，记下的话还在。

```mermaid
flowchart LR
  A[选中有留言的日志行] --> B[记下这句话]
  B --> C[选中另一条日志行]
  C --> D[套用]
  D --> E[命中用这句话和自己的次数]
  C --> F[没记下则拒绝]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 每条日志断点只能自己写留言 | 断点条和右键可记下、再套用；未调试为灰 |
| 主路径 | 一句话只活在写下的那一条 | 套用后另一条命中也用这句话，次数仍是它自己的 |
| 可见面 | 改一条只影响这一条 | 记下的话独立留着；删来源行也不清掉 |

命名模板库、独立图表、分组树仍欠。排序、分组名、HW-W 启停仍挂起。

**写入本面，禁新微文。**

## 开搞 · 2026-12-16（G-BP-BAR · 编通待手测）

断点列表下面有一张命中条。每一条 `[日志]` 占一行：地址、按命中次数长出来的格子、次数。没有日志断点时写「没有日志断点」。点其中一行，上面的列表选中同一条。Soft、硬件断点、内存断点不出现在这张条上。格子顺序跟断点列表。超过 16 次后格子停在 16 个并带一个加号，次数仍写全。

```mermaid
flowchart LR
  A[日志断点] --> B[命中条一行]
  B --> C[地址格子次数]
  B --> D[点一行选中上面同一条]
  A --> E[没有日志断点]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 要选中一条才看到它的次数 | 列表下面同时看见每条日志断点 |
| 主路径 | 次数只写在该行文字里 | 每条有格子，随次数变长 |
| 可见面 | 点列表才选中 | 点命中条也会选中上面同一条 |

命名模板库、独立图表窗、分组树仍欠。排序、分组名、HW-W 启停仍挂起。

**写入本面，禁新微文。**

## 开搞 · 2026-12-16（G-BP-ZERO · 编通待手测）

闸停时选中一条 `[日志]`，点 **清零次数**（断点条或右键）。这一条的命中次数变成 0，下面命中条的格子空掉，留言和断点还在。底栏结论写「已清零次数」。没有选中，或选中的不是日志断点，底栏写「选中的不是日志断点」，次数不动。未闸停时按钮灰。

```mermaid
flowchart LR
  A[选中日志断点] --> B[清零次数]
  B --> C[这一条次数变0]
  C --> D[命中条格子空掉]
  B --> E[不是日志则拒绝]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 次数只增不减 | 多一个「清零次数」 |
| 主路径 | 要删断点才能去掉次数 | 断点和留言还在，次数归零 |
| 失败 | 无这颗按钮 | 不是日志断点就拒绝；未闸停灰 |

别的日志断点，以及 Soft、硬件断点、内存断点的次数不动。「清 hits」仍按原来清 Soft/HW/Mem。命名模板库、独立图表窗、分组树仍欠。排序、分组名、HW-W 启停仍挂起。

**写入本面，禁新微文。**

## 开搞 · 2026-12-17（G-BP-GOTO · 待你编译）

闸停后，在断点列表选中一行，点 **跟到断点**。反汇跟到这一条的地址，底栏写「结论：跟到断点」。没选中，写「请先选中断点」。这一行解析不出地址，写「这一行没有地址」。双击这一行仍是改条件。断点不删、不改启用。未闸停时按钮是灰的。

```mermaid
flowchart LR
  A[闸停并选中断点] --> B[跟到断点]
  B --> C{这一行有地址?}
  C -->|无| D[底栏拒绝]
  C -->|有| E[反汇跟到该址]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 只能复制地址再自己跳 | 点「跟到断点」 |
| 主路径 | 双击是改条件 | 反汇停在断点地址 |
| 失败 | 无这颗按钮 | 没选中或没有地址就拒绝 |

双击、清 hits、禁用启用不改。命名模板库、独立图表窗、分组树仍欠。排序、分组名、HW-W 启停仍挂起。

**写入本面，禁新微文。**

## 开搞 · 2026-12-17（G-BP-HITS · 待你编译）

断点列表里选中一条，点 **复制命中**。剪贴板只有命中次数，例如 `3`，底栏写「结论：已复制命中次数」。这一行没有 `hits=`，按 0 复制。没选中，或选中的是没有地址的提示，写「请先选中断点」。次数读坏了，写「这一行还没有命中」。不清零，不跟地址。未闸停时这颗按钮仍可点。**清 hits**、**跟到断点** 不改。

```mermaid
flowchart LR
  A[选中一条断点] --> B[复制命中]
  B --> C{是一条断点行?}
  C -->|否| D[底栏拒绝]
  C -->|是| E[剪贴板只有次数]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 次数混在断点行里 | 点「复制命中」 |
| 主路径 | 要自己抠 hits= 后面的数 | 剪贴板只剩这个数 |
| 失败 | 无这颗按钮 | 没选中就拒绝 |

清 hits、跟到断点、双击不改。命名模板库、独立图表窗、分组树仍欠。

**写入本面，禁新微文。**

## 开搞 · 2026-12-17（G-T1-HIT · T1 · 编通待手测）

软件断点、硬件断点或内存断点把进程停住后，断点列表选中地址等于当前指令的那一条。底栏写「结论：命中这一条断点」。过滤把这一条藏起来时，写「这一条被过滤挡住了」，不选中别的行。步过、步入、暂停停在没有断点的地址上，不选中，也不说命中。带「日志」或「禁用」的行不选。**删选中** 仍只删当前选中的那一条。

```mermaid
flowchart LR
  A[断点停住] --> B{列表里有这一址?}
  B -->|有且可见| C[选中并写命中]
  B -->|被过滤| D[底栏说被挡住]
  B -->|没有| E[不选中]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 停住后列表没有选中 | 选中刚命中的那一条 |
| 主路径 | 地址只在日志里 | 底栏写命中这一条 |
| 失败 | 过滤后不知道哪条 | 写明被过滤挡住 |

步过停在普通指令上不说命中。分组树、按命中排序仍挂起。

**写入本面，禁新微文。**

## 完成定义 · 2026-12-17（G-T1-WALK · T1 层包 · 编通待手测）

软件断点能下、能停、知道是哪一个、能删。点 **Soft@行** 或 **Soft@CIP** 后列表出现这一条，底栏写「结论：已下这一条断点」。继续跑到这一条时闸停，列表选中它，底栏只写「结论：命中这一条断点」，不再叠一句「已停在当前指令」。点 **删选中**，列表这条消失，底栏写「结论：已删这一条断点」。反汇这一行没有地址、没选中要删的行，底栏拒绝。已有断点或 SetBPX 失败仍走原来的失败句。硬件断点、内存断点、日志断点、分组树不进本层。

```mermaid
flowchart LR
  A[Soft@行或CIP] --> B[列表有这一条]
  B --> C[继续命中]
  C --> D[选中并写命中]
  D --> E[删选中列表没了]
```

| 面 | 改前 | 改后 |
|----|------|------|
| 用户入口 | 下 Soft 只写引擎日志 | 底栏「已下这一条断点」 |
| 主路径 | 命中叠两句停+命中 | 命中只说这一条 |
| 失败 | Soft@行/删选中无选中不说话 | 写明没有地址或请先选中 |

对照：【NovusDbg】N-27 Soft 下/停/删的可走子集。仍欠 HW/Mem 层与分组树。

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
| 2026-12-17 | G-T1-WALK 层包：下/停/认/删 Soft；命中不叠 T0 总括 |
