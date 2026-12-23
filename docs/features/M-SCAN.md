# M-SCAN · 扫描与地址表（辅）

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

扫表主路径、地址表套件

## 附件 / FB 文档

- [fb-scan-core.md](fb-scan-core.md)
- [fb-table-suite.md](fb-table-suite.md)
- [fb-scan-invert-filter.md](fb-scan-core.md)
- [fb-table-refresh-values.md](fb-table-suite.md)
- [fb-scan-add-selected.md](fb-scan-core.md)
- [fb-aob-hit-count.md](fb-scan-core.md)

## 交叉引用

- 调试主列优先；本模块为辅

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| R-1521 | MCP | `nl_scan` / 桥 `scan string utf8\|utf16 [ci] TEXT` → `startStringScan`（与页顶字符串扫同引擎） |
| R-1522 | MCP | `novuslab_mcp.py` schema：`action=string` + `utf16` + `case_insensitive` |
| R-1523 | MCP | [mcp-bridge.md](../../NovusLab/docs/mcp-bridge.md) 表项同步 |
| R-1524 | SCAN | 【NovusDbg】进程范围：当前 / 含子进程 / 指定 PID + Process 列 |
| R-1525 | MCP | LessonSnap `scan set scope\|pid` · `scan targets` · hits 带 pid/proc |
| R-471 | SCAN | 结果「反选过滤」勾选 |

**对照 · R-1521～1523（MCP 字符串扫）**：宿主【ForgeLab】页顶字符串扫 · 取块 `ScanWorkerClient::startStringScan` + `novus_scan::StringScanner` · 关系=复刻子集到 MCP（utf8/utf16/ci；正则未接线）· 仍欠宿主=regex/通配 MCP 面。  
**旁注 ·【NovusDbg】内存搜索页**：`src/third_party/novus_scan` **vendor 拷贝**（钉版见该树 `VENDOR_SOURCE.txt`；与【ForgeLab】同引擎族，日常改 NovusDbg 不外指 WC）；`ExactDwordScanner` / `AobScanner` / `StringScanner`；Next 模式序对齐 `novus_scan::NextMode`。CMake：`cmake/novus-scan.cmake`（默认仓内路径）。编通后手测。  
**2026-12-23**：`StringScanner` UTF-16 跨 1MB 块 `carry` 奇偶错位会只命中首块 → 按绝对偶地址起步 + keep 按 `unit`；【NovusDbg】结果表补 **Copy Line**（整行 Address/Value/Module，Ctrl+C）对齐宿主 StdTable。  
**对照 · R-1524～1525（进程范围 Scope A）**：宿主【ForgeLab】`ProcessAnchor` Toolhelp · 取块 `novus_scan::ProcessTargets` + Memory Search Scope / LessonSnap MCP · 关系=复刻子集（当前/子孙/指定 pid；未做 DLL 模块面）· 仍欠宿主=按模块名限扫。  
**2026-12-23 手测坑**：【NovusDbg】附加 `C助手…portable`（父）时，UTF-8「当前授权码」在子进程 `ai-assistant-tauri`（如 `24BB2CB76C3`）→ Scope=**Current** 必 0；须 **Include children** 或 Specific 选子 PID。0 命中且有子进程时状态栏给 Tip（MemorySearchView）。  
**同日**：ForgeLab 曾 2 命中时第二址 `…8853` 随后被清零 → 现引擎只 1 条是真相；Value 列勿因窗内后续非法 UTF-8 整段拒解再 fallback UTF-16（乱码）——改 valid-prefix + 禁 Utf8 命中 fallback。  
**同日 · Scope A 跟视图**：子进程命中右键「Attach to this process & Follow Dump/Disasm」；或点 Follow 时确认 → `DetachOnAttach=1` + `attach .pid` → `initialized/paused` 后跟 Dump（【NovusDbg】MemorySearchView；有意差异：不杀父进程）。  
**同日 · 扫表→Watch**：结果右键「加入监听」/`AddWatch addr, ascii|unicode|uint|float`（字符串按命中编码）；子进程命中同槽「附加并加入监听」。查看面 = CPU Dump → Watch 页（非独立「地址表」窗）。有意差异：【ForgeLab】地址表套件未整面移植。  
**同日 · 动态刷新**：原 `dynamicTickSlot` 对 String/AOB 因 `valueSizeBytes()==0` 直接 return → 勾了「动态刷新」数值列也不跟；改为走 `displayValueForHit` 重读（子进程仍 `novus_scan::readBytes`）。注意：扫到的是标签文案时，改输入框不会动该址。  
**同日 · 字符串再次扫描**：原 Next 仅 `valueType<=Double` 灰掉；现字符串首扫有结果后可「再次扫描」= 对先前命中做 Exact 复验（UTF-8/16 按 `strEnc`；子进程 `readBytes`）。AOB 仍仅首次。  
**同日 · 模块列空址说明**：无 PE 命中时不再留空；`VirtualQueryEx` 标 `私有·堆/运行时` / `映射` / `映像(无模块名)` / `保留页` 等（列名 Module / Region）。有意差异：不是伪造模块名。  
**同日 · 结果选中删除**：列表本就 ExtendedSelection；补「删除选中」按钮/右键/Del，以及全选（Ctrl+A）。只从表与 `mHits` 去掉，不写目标内存；清空仍用 Clear。

| R-472 | SCAN | 显示 shown/total 计数 |
| R-473 | SCAN | 与子串过滤叠加 |
| R-474 | SCAN | 反选+空针=全显 |
| R-475 | SCAN | 无命中诚实文案 |
| R-476 | SCAN | 导出仍跟过滤源策略不回归 |
| R-477 | SCAN | 复制全部址跟可见过滤 |
| R-478 | SCAN | 文档 |
| R-511 | SCAN | 刷值可限「当前可见过滤行」 |
| R-512 | SCAN | 成功/失败/变化计数 |
| R-513 | SCAN | 变化行标记 |
| R-514 | SCAN | 底栏「结论：」一行 |
| R-515 | SCAN | 面板状态标签 |
| R-516 | SCAN | 空表/无 pid 诚实 |
| R-517 | SCAN | 刷新后列表仍跟过滤 |
| R-518 | SCAN | 文档 |
| R-551 | SCAN | 结果列表多选 |
| R-552 | SCAN | 「选中入表」按钮 |
| R-553 | SCAN | 选中行→地址表 |
| R-554 | SCAN | 指针行走既有链入表 |
| R-555 | SCAN | 无选中诚实提示 |
| R-556 | SCAN | >100 确认 |
| R-557 | SCAN | 底栏结论计数 |
| R-558 | SCAN | 文档 |
| R-591 | AOB | 记录上次 AOB 限模块名 |
| R-592 | AOB | 扫完底栏「结论：AOB 命中 N」 |
| R-593 | AOB | 结论附「限模块 X」或「全进程」 |
| R-594 | AOB | 结果区状态条同步提示 |
| R-595 | AOB | 0 命中仍给结论 |
| R-596 | AOB | 非 AOB 扫不改本提示 |
| R-597 | AOB | 对话框限模块文案加厚 |
| R-598 | AOB | 文档 |
| R-1351 | SCAN | 扫描结果导出记住上次路径（`scanResultsExport`） |
| R-1352 | SCAN | 空路径回落默认文件名 |
| R-1353 | SCAN | 失败不写坏路径 |
| R-1354 | SCAN | 空结果诚实拒 |
| R-1355 | SCAN | 与地址表文本导出键分家 |
| R-1356 | SCAN | 复制结果址不回归 |
| R-1357 | SCAN | 本刀不做 CE 结果格式对齐 |
| R-1358 | SCAN | 加厚 [fb-scan-core.md](fb-scan-core.md) / [fb-table-suite.md](fb-table-suite.md) |
| R-1361 | TABLE | 地址表文本导出记住上次路径（`tableTextExport`） |
| R-1362 | TABLE | 空路径回落默认文件名 |
| R-1363 | TABLE | 失败不写坏路径 |
| R-1364 | TABLE | 空表诚实拒 |
| R-1365 | TABLE | 与扫描结果键分家 |
| R-1366 | TABLE | 存盘 CT/nltable 不回归 |
| R-1367 | TABLE | 本刀不做 CT 文本双写 |
| R-1368 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：扫描结果导出路径 R-1351～1358 · 地址表文本导出路径 R-1361～1368。

| ID | 域 | 要点 |
|----|----|------|
| R-1391 | TABLE | 冻行导出记住上次路径（`frozenExport`） |
| R-1392 | TABLE | 空路径回落默认文件名 |
| R-1393 | TABLE | 失败不写坏路径 |
| R-1394 | TABLE | 无冻行诚实拒 |
| R-1395 | TABLE | 与未冻/文本键分家 |
| R-1396 | TABLE | 全冻/解冻不回归 |
| R-1397 | TABLE | 本刀不做 CT 冻态双写 |
| R-1398 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1401 | TABLE | 未冻行导出记住上次路径（`unfrozenExport`） |
| R-1402 | TABLE | 空路径回落默认文件名 |
| R-1403 | TABLE | 失败不写坏路径 |
| R-1404 | TABLE | 无未冻行诚实拒 |
| R-1405 | TABLE | 与冻行键分家 |
| R-1406 | TABLE | 复制未冻址不回归 |
| R-1407 | TABLE | 本刀不做 CT 文本双写 |
| R-1408 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1411 | TABLE | 有备注行导出记住上次路径（`describedExport`） |
| R-1412 | TABLE | 空路径回落默认文件名 |
| R-1413 | TABLE | 失败不写坏路径 |
| R-1414 | TABLE | 无备注行诚实拒 |
| R-1415 | TABLE | 与分组键分家 |
| R-1416 | TABLE | 粘贴备注不回归 |
| R-1417 | TABLE | 本刀不做备注列编辑器 |
| R-1418 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1421 | TABLE | 有分组行导出记住上次路径（`groupedExport`） |
| R-1422 | TABLE | 空路径回落默认文件名 |
| R-1423 | TABLE | 失败不写坏路径 |
| R-1424 | TABLE | 无分组行诚实拒 |
| R-1425 | TABLE | 与备注键分家 |
| R-1426 | TABLE | 粘贴分组不回归 |
| R-1427 | TABLE | 本刀不做分组树 GUI |
| R-1428 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1431 | TABLE | 地址表存盘记住上次路径（`tableSave`；加载同键） |
| R-1432 | TABLE | 空路径允许空起步 |
| R-1433 | TABLE | 成功才写路径 |
| R-1434 | TABLE | CT / nltable.json 均可 |
| R-1435 | TABLE | 与文本导出键分家 |
| R-1436 | TABLE | 清空表不回归 |
| R-1437 | TABLE | 本刀不做自动持久化 |
| R-1438 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：冻/未冻/备注/分组导出 + 存盘路径 R-1391～1438。

| ID | 域 | 要点 |
|----|----|------|
| R-1511 | TABLE | 工具「导出冻行」接 `frozenExport`（与扫表入口同键） |
| R-1512 | TABLE | 空路径回落默认文件名 |
| R-1513 | TABLE | 失败不写坏路径 |
| R-1514 | TABLE | 无冻行诚实拒 |
| R-1515 | TABLE | 与扫表冻行导出不打架 |
| R-1516 | TABLE | 全冻/解冻不回归 |
| R-1517 | TABLE | 本刀不做 CT 冻态双写 |
| R-1518 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：工具冻行导出同键 R-1511～1518。

| ID | 域 | 要点 |
|----|----|------|
| R-1611 | TABLE | 无备注行导出记住上次路径（`undescribedExport`） |
| R-1612 | TABLE | 空路径回落默认文件名 |
| R-1613 | TABLE | 失败不写坏路径 |
| R-1614 | TABLE | 无命中诚实拒 |
| R-1615 | TABLE | 与有备注键分家 |
| R-1616 | TABLE | 粘贴备注不回归 |
| R-1617 | TABLE | 本刀不做备注列编辑器 |
| R-1618 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1621 | TABLE | 有组有备注导出记住上次路径（`groupedDescribedExport`） |
| R-1622 | TABLE | 空路径回落默认文件名 |
| R-1623 | TABLE | 失败不写坏路径 |
| R-1624 | TABLE | 无命中诚实拒 |
| R-1625 | TABLE | 与分组/备注单键分家 |
| R-1626 | TABLE | 分组粘贴不回归 |
| R-1627 | TABLE | 本刀不做分组树 GUI |
| R-1628 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1631 | TABLE | 有组无备注导出记住上次路径（`groupedUndescribedExport`） |
| R-1632 | TABLE | 空路径回落默认文件名 |
| R-1633 | TABLE | 失败不写坏路径 |
| R-1634 | TABLE | 无命中诚实拒 |
| R-1635 | TABLE | 与有组有备注键分家 |
| R-1636 | TABLE | 全冻不回归 |
| R-1637 | TABLE | 本刀不做分组树 GUI |
| R-1638 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1641 | TABLE | 无分组行导出记住上次路径（`ungroupedExport`） |
| R-1642 | TABLE | 空路径回落默认文件名 |
| R-1643 | TABLE | 失败不写坏路径 |
| R-1644 | TABLE | 无命中诚实拒 |
| R-1645 | TABLE | 与有分组键分家 |
| R-1646 | TABLE | 文本导出不回归 |
| R-1647 | TABLE | 本刀不做分组树 GUI |
| R-1648 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1681 | TABLE | 无组有备注导出记住上次路径（`ungroupedDescribedExport`） |
| R-1682 | TABLE | 空路径回落默认文件名 |
| R-1683 | TABLE | 失败不写坏路径 |
| R-1684 | TABLE | 无命中诚实拒 |
| R-1685 | TABLE | 与无组无备注/有组有备注分家 |
| R-1686 | TABLE | 存盘不回归 |
| R-1687 | TABLE | 本刀不做分组树 GUI |
| R-1688 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1691 | TABLE | 无组无备注导出记住上次路径（`ungroupedUndescribedExport`） |
| R-1692 | TABLE | 空路径回落默认文件名 |
| R-1693 | TABLE | 失败不写坏路径 |
| R-1694 | TABLE | 无命中诚实拒 |
| R-1695 | TABLE | 与无组有备注键分家 |
| R-1696 | TABLE | 存盘不回归 |
| R-1697 | TABLE | 本刀不做分组树 GUI |
| R-1698 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：表组合导出路径 R-1611～1648 · R-1681～1688 · R-1691～1698。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表组合导出对话框 | 复刻子集 | 分组树 GUI / 完整组合过滤器 |

| ID | 域 | 要点 |
|----|----|------|
| R-1971 | TABLE | 有组有指针导出记住上次路径（`groupedPointerExport`） |
| R-1972 | TABLE | 空路径回落默认文件名 |
| R-1973 | TABLE | 失败不写坏路径 |
| R-1974 | TABLE | 无命中诚实拒 |
| R-1975 | TABLE | 与无组有指针键分家 |
| R-1976 | TABLE | 存盘不回归 |
| R-1977 | TABLE | 本刀不做分组树 GUI |
| R-1978 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1981 | TABLE | 无组有指针导出记住上次路径（`ungroupedPointerExport`） |
| R-1982 | TABLE | 空路径回落默认文件名 |
| R-1983 | TABLE | 失败不写坏路径 |
| R-1984 | TABLE | 无命中诚实拒 |
| R-1985 | TABLE | 与有组有指针键分家 |
| R-1986 | TABLE | 存盘不回归 |
| R-1987 | TABLE | 本刀不做分组树 GUI |
| R-1988 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-1991 | TABLE | 有备注有指针导出记住上次路径（`describedPointerExport`） |
| R-1992 | TABLE | 空路径回落默认文件名 |
| R-1993 | TABLE | 失败不写坏路径 |
| R-1994 | TABLE | 无命中诚实拒 |
| R-1995 | TABLE | 与无备注有指针键分家 |
| R-1996 | TABLE | 存盘不回归 |
| R-1997 | TABLE | 本刀不做分组树 GUI |
| R-1998 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2001 | TABLE | 冻且有指针导出记住上次路径（`frozenPointerExport`） |
| R-2002 | TABLE | 空路径回落默认文件名 |
| R-2003 | TABLE | 失败不写坏路径 |
| R-2004 | TABLE | 无命中诚实拒 |
| R-2005 | TABLE | 与未冻有指针键分家 |
| R-2006 | TABLE | 存盘不回归 |
| R-2007 | TABLE | 本刀不做分组树 GUI |
| R-2008 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：指针组合导出路径 R-1971～2008。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表指针组合导出 | 复刻子集 | 未冻有指针 · 分组树 GUI 仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2011 | TABLE | 未冻有指针导出记住上次路径（`unfrozenPointerExport`） |
| R-2012 | TABLE | 空路径回落默认文件名 |
| R-2013 | TABLE | 失败不写坏路径 |
| R-2014 | TABLE | 无命中诚实拒 |
| R-2015 | TABLE | 与冻指针键分家 |
| R-2016 | TABLE | 存盘不回归 |
| R-2017 | TABLE | 本刀不做分组树 GUI |
| R-2018 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2021 | TABLE | 冻且有组导出记住上次路径（`frozenGroupedExport`） |
| R-2022 | TABLE | 空路径回落默认文件名 |
| R-2023 | TABLE | 失败不写坏路径 |
| R-2024 | TABLE | 无命中诚实拒 |
| R-2025 | TABLE | 与未冻有组键分家 |
| R-2026 | TABLE | 存盘不回归 |
| R-2027 | TABLE | 本刀不做分组树 GUI |
| R-2028 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2031 | TABLE | 冻且有备注导出记住上次路径（`frozenDescribedExport`） |
| R-2032 | TABLE | 空路径回落默认文件名 |
| R-2033 | TABLE | 失败不写坏路径 |
| R-2034 | TABLE | 无命中诚实拒 |
| R-2035 | TABLE | 与未冻有备注键分家 |
| R-2036 | TABLE | 存盘不回归 |
| R-2037 | TABLE | 本刀不做分组树 GUI |
| R-2038 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2041 | TABLE | 未冻有组导出记住上次路径（`unfrozenGroupedExport`） |
| R-2042 | TABLE | 空路径回落默认文件名 |
| R-2043 | TABLE | 失败不写坏路径 |
| R-2044 | TABLE | 无命中诚实拒 |
| R-2045 | TABLE | 与冻有组键分家 |
| R-2046 | TABLE | 存盘不回归 |
| R-2047 | TABLE | 本刀不做分组树 GUI |
| R-2048 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2051 | TABLE | 未冻有备注导出记住上次路径（`unfrozenDescribedExport`） |
| R-2052 | TABLE | 空路径回落默认文件名 |
| R-2053 | TABLE | 失败不写坏路径 |
| R-2054 | TABLE | 无命中诚实拒 |
| R-2055 | TABLE | 与冻有备注键分家 |
| R-2056 | TABLE | 存盘不回归 |
| R-2057 | TABLE | 本刀不做分组树 GUI |
| R-2058 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2061 | TABLE | 未冻无组导出记住上次路径（`unfrozenUngroupedExport`） |
| R-2062 | TABLE | 空路径回落默认文件名 |
| R-2063 | TABLE | 失败不写坏路径 |
| R-2064 | TABLE | 无命中诚实拒 |
| R-2065 | TABLE | 与冻无组键分家 |
| R-2066 | TABLE | 存盘不回归 |
| R-2067 | TABLE | 本刀不做分组树 GUI |
| R-2068 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2071 | TABLE | 冻且无组导出记住上次路径（`frozenUngroupedExport`） |
| R-2072 | TABLE | 空路径回落默认文件名 |
| R-2073 | TABLE | 失败不写坏路径 |
| R-2074 | TABLE | 无命中诚实拒 |
| R-2075 | TABLE | 与未冻无组键分家 |
| R-2076 | TABLE | 存盘不回归 |
| R-2077 | TABLE | 本刀不做分组树 GUI |
| R-2078 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2081 | TABLE | 未冻无备注导出记住上次路径（`unfrozenUndescribedExport`） |
| R-2082 | TABLE | 空路径回落默认文件名 |
| R-2083 | TABLE | 失败不写坏路径 |
| R-2084 | TABLE | 无命中诚实拒 |
| R-2085 | TABLE | 与冻无备注键分家 |
| R-2086 | TABLE | 存盘不回归 |
| R-2087 | TABLE | 本刀不做分组树 GUI |
| R-2088 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：未冻指针 + 冻/未冻·组/备注/无组/无备注组合导出路径 R-2011～2088。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表冻态×组/备注组合导出 | 复刻子集 | 冻无备注 · 分组树 GUI 仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2091 | TABLE | 冻且无备注导出记住上次路径（`frozenUndescribedExport`） |
| R-2092 | TABLE | 空路径回落默认文件名 |
| R-2093 | TABLE | 失败不写坏路径 |
| R-2094 | TABLE | 无命中诚实拒 |
| R-2095 | TABLE | 与未冻无备注键分家 |
| R-2096 | TABLE | 存盘不回归 |
| R-2097 | TABLE | 本刀不做分组树 GUI |
| R-2098 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2101 | TABLE | 未冻无指针导出记住上次路径（`unfrozenNonPointerExport`） |
| R-2102 | TABLE | 空路径回落默认文件名 |
| R-2103 | TABLE | 失败不写坏路径 |
| R-2104 | TABLE | 无命中诚实拒 |
| R-2105 | TABLE | 与冻无指针键分家 |
| R-2106 | TABLE | 存盘不回归 |
| R-2107 | TABLE | 本刀不做分组树 GUI |
| R-2108 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2111 | TABLE | 冻且无指针导出记住上次路径（`frozenNonPointerExport`） |
| R-2112 | TABLE | 空路径回落默认文件名 |
| R-2113 | TABLE | 失败不写坏路径 |
| R-2114 | TABLE | 无命中诚实拒 |
| R-2115 | TABLE | 与未冻无指针键分家 |
| R-2116 | TABLE | 存盘不回归 |
| R-2117 | TABLE | 本刀不做分组树 GUI |
| R-2118 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2121 | TABLE | 有备注无指针导出记住上次路径（`describedNonPointerExport`） |
| R-2122 | TABLE | 空路径回落默认文件名 |
| R-2123 | TABLE | 失败不写坏路径 |
| R-2124 | TABLE | 无命中诚实拒 |
| R-2125 | TABLE | 与无备注无指针键分家 |
| R-2126 | TABLE | 存盘不回归 |
| R-2127 | TABLE | 本刀不做分组树 GUI |
| R-2128 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2131 | TABLE | 无备注无指针导出记住上次路径（`undescribedNonPointerExport`） |
| R-2132 | TABLE | 空路径回落默认文件名 |
| R-2133 | TABLE | 失败不写坏路径 |
| R-2134 | TABLE | 无命中诚实拒 |
| R-2135 | TABLE | 与有备注无指针键分家 |
| R-2136 | TABLE | 存盘不回归 |
| R-2137 | TABLE | 本刀不做分组树 GUI |
| R-2138 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2141 | TABLE | 无组无指针导出记住上次路径（`ungroupedNonPointerExport`） |
| R-2142 | TABLE | 空路径回落默认文件名 |
| R-2143 | TABLE | 失败不写坏路径 |
| R-2144 | TABLE | 无命中诚实拒 |
| R-2145 | TABLE | 与有组无指针键分家 |
| R-2146 | TABLE | 存盘不回归 |
| R-2147 | TABLE | 本刀不做分组树 GUI |
| R-2148 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2151 | TABLE | 有组无指针导出记住上次路径（`groupedNonPointerExport`） |
| R-2152 | TABLE | 空路径回落默认文件名 |
| R-2153 | TABLE | 失败不写坏路径 |
| R-2154 | TABLE | 无命中诚实拒 |
| R-2155 | TABLE | 与无组无指针键分家 |
| R-2156 | TABLE | 存盘不回归 |
| R-2157 | TABLE | 本刀不做分组树 GUI |
| R-2158 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2161 | TABLE | 无备注有指针导出记住上次路径（`undescribedPointerExport`） |
| R-2162 | TABLE | 空路径回落默认文件名 |
| R-2163 | TABLE | 失败不写坏路径 |
| R-2164 | TABLE | 无命中诚实拒 |
| R-2165 | TABLE | 与有备注有指针键分家 |
| R-2166 | TABLE | 存盘不回归 |
| R-2167 | TABLE | 本刀不做分组树 GUI |
| R-2168 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-15 **编通待手测**：冻无备注 + 无指针组合 + 无备注有指针导出路径 R-2091～2168。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表无指针/指针组合导出 | 复刻子集 | *Only 址导出变体 · 分组树 GUI 仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2561 | TABLE | 冻且有备注行2导出记住上次路径（`frozenDescribedRows2Export`） |
| R-2562 | TABLE | 空路径回落默认文件名 |
| R-2563 | TABLE | 失败不写坏路径 |
| R-2564 | TABLE | 无命中可空文件 |
| R-2565 | TABLE | 与 `frozenDescribedExport` 键分家 |
| R-2566 | TABLE | 存盘不回归 |
| R-2567 | TABLE | 本刀不做分组树 GUI |
| R-2568 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2571 | TABLE | 冻且有组址2导出记住上次路径（`frozenGroupedAddrs2Export`） |
| R-2572 | TABLE | 空路径回落默认文件名 |
| R-2573 | TABLE | 失败不写坏路径 |
| R-2574 | TABLE | 无命中可空文件 |
| R-2575 | TABLE | 与冻且有组行键分家 |
| R-2576 | TABLE | 存盘不回归 |
| R-2577 | TABLE | 本刀不做分组树 GUI |
| R-2578 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2581 | TABLE | 冻且无组行2导出记住上次路径（`frozenUngroupedRows2Export`） |
| R-2582 | TABLE | 空路径回落默认文件名 |
| R-2583 | TABLE | 失败不写坏路径 |
| R-2584 | TABLE | 无命中可空文件 |
| R-2585 | TABLE | 与冻且有组行2键分家 |
| R-2586 | TABLE | 存盘不回归 |
| R-2587 | TABLE | 本刀不做分组树 GUI |
| R-2588 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2591 | TABLE | 冻且无备注址2导出记住上次路径（`frozenUndescribedAddrs2Export`） |
| R-2592 | TABLE | 空路径回落默认文件名 |
| R-2593 | TABLE | 失败不写坏路径 |
| R-2594 | TABLE | 无命中可空文件 |
| R-2595 | TABLE | 与冻无备注行键分家 |
| R-2596 | TABLE | 存盘不回归 |
| R-2597 | TABLE | 本刀不做分组树 GUI |
| R-2598 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2601 | TABLE | 冻且有指针行2导出记住上次路径（`frozenPointerRows2Export`） |
| R-2602 | TABLE | 空路径回落默认文件名 |
| R-2603 | TABLE | 失败不写坏路径 |
| R-2604 | TABLE | 无命中可空文件 |
| R-2605 | TABLE | 与 `frozenPointerExport` 键分家 |
| R-2606 | TABLE | 存盘不回归 |
| R-2607 | TABLE | 本刀不做分组树 GUI |
| R-2608 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2611 | TABLE | 冻且有组行2导出记住上次路径（`frozenGroupedRows2Export`） |
| R-2612 | TABLE | 空路径回落默认文件名 |
| R-2613 | TABLE | 失败不写坏路径 |
| R-2614 | TABLE | 无命中可空文件 |
| R-2615 | TABLE | 与 `frozenGroupedExport` 键分家 |
| R-2616 | TABLE | 存盘不回归 |
| R-2617 | TABLE | 本刀不做分组树 GUI |
| R-2618 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2621 | TABLE | 冻且有备注址2导出记住上次路径（`frozenDescribedAddrs2Export`） |
| R-2622 | TABLE | 空路径回落默认文件名 |
| R-2623 | TABLE | 失败不写坏路径 |
| R-2624 | TABLE | 无命中可空文件 |
| R-2625 | TABLE | 与冻且有备注行2键分家 |
| R-2626 | TABLE | 存盘不回归 |
| R-2627 | TABLE | 本刀不做分组树 GUI |
| R-2628 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2631 | TABLE | 冻且有组址3导出记住上次路径（`frozenGroupedAddrs3Export`） |
| R-2632 | TABLE | 空路径回落默认文件名 |
| R-2633 | TABLE | 失败不写坏路径 |
| R-2634 | TABLE | 无命中可空文件 |
| R-2635 | TABLE | 与冻且有组址2键分家 |
| R-2636 | TABLE | 存盘不回归 |
| R-2637 | TABLE | 本刀不做分组树 GUI |
| R-2638 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-16 **编通待手测**：冻备注/组/指针行·址变体导出路径 R-2561～2638。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表冻×备注/组/指针导出变体 | 复刻子集 | 更多 *Only 变体 · 分组树 GUI 仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2641 | TABLE | 冻且有备注行3导出记住上次路径（`frozenDescribedRows3Export`） |
| R-2642 | TABLE | 空路径回落默认文件名 |
| R-2643 | TABLE | 失败不写坏路径 |
| R-2644 | TABLE | 无命中可空文件 |
| R-2645 | TABLE | 与行2键分家 |
| R-2646 | TABLE | 存盘不回归 |
| R-2647 | TABLE | 本刀不做分组树 GUI |
| R-2648 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2651 | TABLE | 有指针有组行导出记住上次路径（`pointerGroupedRowsExport`） |
| R-2652 | TABLE | 空路径回落默认文件名 |
| R-2653 | TABLE | 失败不写坏路径 |
| R-2654 | TABLE | 无命中可空文件 |
| R-2655 | TABLE | 与有指针行键分家 |
| R-2656 | TABLE | 存盘不回归 |
| R-2657 | TABLE | 本刀不做分组树 GUI |
| R-2658 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2661 | TABLE | 有指针有备注址导出记住上次路径（`pointerDescribedAddrsExport`） |
| R-2662 | TABLE | 空路径回落默认文件名 |
| R-2663 | TABLE | 失败不写坏路径 |
| R-2664 | TABLE | 无命中可空文件 |
| R-2665 | TABLE | 与有指针有备注行键分家 |
| R-2666 | TABLE | 存盘不回归 |
| R-2667 | TABLE | 本刀不做分组树 GUI |
| R-2668 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2671 | TABLE | 冻行导出记住上次路径（`frozenRowsNl589Export`） |
| R-2672 | TABLE | 空路径回落默认文件名 |
| R-2673 | TABLE | 失败不写坏路径 |
| R-2674 | TABLE | 无命中可空文件 |
| R-2675 | TABLE | 与 `frozenExport` 键分家 |
| R-2676 | TABLE | 存盘不回归 |
| R-2677 | TABLE | 本刀不做分组树 GUI |
| R-2678 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2681 | TABLE | 有组行导出记住上次路径（`groupedRowsNl591Export`） |
| R-2682 | TABLE | 空路径回落默认文件名 |
| R-2683 | TABLE | 失败不写坏路径 |
| R-2684 | TABLE | 无命中可空文件 |
| R-2685 | TABLE | 与有组旧键分家 |
| R-2686 | TABLE | 存盘不回归 |
| R-2687 | TABLE | 本刀不做分组树 GUI |
| R-2688 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2691 | TABLE | 有备注行导出记住上次路径（`describedRowsNl593Export`） |
| R-2692 | TABLE | 空路径回落默认文件名 |
| R-2693 | TABLE | 失败不写坏路径 |
| R-2694 | TABLE | 无命中可空文件 |
| R-2695 | TABLE | 与有备注旧键分家 |
| R-2696 | TABLE | 存盘不回归 |
| R-2697 | TABLE | 本刀不做分组树 GUI |
| R-2698 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2701 | TABLE | 有指针行导出记住上次路径（`pointerRowsNl595Export`） |
| R-2702 | TABLE | 空路径回落默认文件名 |
| R-2703 | TABLE | 失败不写坏路径 |
| R-2704 | TABLE | 无命中可空文件 |
| R-2705 | TABLE | 与有指针旧键分家 |
| R-2706 | TABLE | 存盘不回归 |
| R-2707 | TABLE | 本刀不做分组树 GUI |
| R-2708 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |
| R-2711 | TABLE | 冻且有组行导出记住上次路径（`frozenGroupedRowsNl597Export`） |
| R-2712 | TABLE | 空路径回落默认文件名 |
| R-2713 | TABLE | 失败不写坏路径 |
| R-2714 | TABLE | 无命中可空文件 |
| R-2715 | TABLE | 与冻且有组行2键分家 |
| R-2716 | TABLE | 存盘不回归 |
| R-2717 | TABLE | 本刀不做分组树 GUI |
| R-2718 | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-16 **编通待手测**：冻备注行3/指针组合 + 冻·组·备注·指针·冻组行导出路径 R-2641～2718。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表组合导出变体 | 复刻子集 | 更多 *Only 变体 · 分组树 GUI 仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2721～3728 | TABLE | 剩余 101 处硬编码 `novuslab-*` 导出一次性补 `*/lastPath`（每处 8 行薄刀合账；键见 [fb-table-suite.md](fb-table-suite.md) 加厚段） |
| R-2721a | TABLE | 空路径回落默认文件名（全批） |
| R-2721b | TABLE | 失败不写坏路径（全批） |
| R-2721c | TABLE | 各键分家、互不覆盖 |
| R-2721d | TABLE | 存盘不回归 |
| R-2721e | TABLE | 本刀不做分组树 GUI |
| R-2721f | TABLE | 螺旋目标：MainWindow 内无裸 `novuslab-*` Save 对话框 |
| R-2721g | TABLE | 加厚 [fb-table-suite.md](fb-table-suite.md) |

- 2026-12-16 **编通待手测**：剩余 101 处地址表/组合导出路径一次性收口 R-2721～3728。
- 2026-12-17 **待你编译**：G-SCAN-GO。
- 2026-12-17 **待你编译**：G-TBL-GO。
- 2026-12-17 **待你编译**：G-TBL-DEL。
- 2026-12-17 **待你编译**：G-SCAN-VAL。
- 2026-12-17 **待你编译**：G-TBL-DESC。
- 2026-12-17 **待你编译**：G-UX-SCAN-TABLE。
- 2026-12-18 **待你编译**：G-UX-SCAN-HINT。
- 2026-12-18 **待你编译**：G-UX-SCAN-MENU。
- 2026-12-18 **待你编译**：G-UX-TABLE-HINT。
- 2026-12-18 **待你编译**：G-UX-FILTER-HINT。
- 2026-12-18 **待你编译**：G-UX-TABLE-LOG。
- 2026-12-18 **待你编译**：G-UX-DESC-HINT。
- 2026-12-18 **编通待手测**：G-UX-TABLE-PATH。
- 2026-12-18 **编通待手测**：G-UX-SCAN-LOG。
- 2026-12-21 **待你编译**：G-UX-SCAN-BAR。
- 2026-12-18 **手测 OK**：G-SCAN-PTRW。
- 2026-12-18 **手测 OK**：G-TBL-TREE。
- 2026-12-17 **手测 OK**：G-T3-SCAN（随层包）。
- 2026-12-17 **手测 OK**：G-T3-WIDTH（随层包）。
- 2026-12-17 **手测 OK**：G-T3-WALK（用户「测试通过」）。

| ID | 域 | 要点 |
|----|----|------|
| G-SCAN-GO | SCAN | 【ForgeLab】跟到反汇：选中一条扫表结果，点「跟到反汇」或右键「反汇编」，切顶栏调试 Tab，反汇钉目标址（◇），不在扫描页加反汇列表。指针行优先跟目标。没选中写「请先选中结果」。没有地址写「这一行没有地址」。未进调试写「请先进入调试」。双击仍加入地址表。待你编译。仍欠：CE 结果格式。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-TBL-GO | TABLE | 【ForgeLab】跟表行：选中地址表里的一行，点「跟表行」或右键「反汇编」，切顶栏调试 Tab，反汇钉有效址（◇）。没选中或选中组头，写「请先选中表行」。有效地址是 0，写「这一行没有地址」。未进调试写「请先进入调试」。Dump 此址不改。待你编译。仍欠：分组树 GUI。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-TBL-DEL | TABLE | 【ForgeLab】删除：选中地址表里的一行再点「删除」，这一行消失，底栏写「结论：已删除这行」。没选中或选中组头，写「请先选中表行」。这一行已经不在表里，写「这一行已经不在」。跟表行不改。待你编译。仍欠：分组树 GUI。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-SCAN-VAL | SCAN | 【ForgeLab】复制这个值：选中一条带等号的扫表结果，点「复制这个值」，剪贴板只有等号后面那一段，地址不带上。值可以是 0。没选中写「请先选中结果」。指针行或没有等号写「这一行没有值」。复制址仍复制地址。跟到反汇不改。待你编译。仍欠：CE 结果格式。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-TBL-DESC | TABLE | 【ForgeLab】复制描述：选中地址表里带「」的一行，点「复制描述」，剪贴板只有引号里的描述。没选中或是组头，写「请先选中表行」。没有描述写「这一行没有描述」。跟表行不改。删除不改。待你编译。仍欠：分组树 GUI。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-T3-SCAN | T3 | 【ForgeLab】闸停后，光标在 RIP/RSP/RAX～R15 行，点「扫这个值」。切到扫描页，用这个十六进制做一次精确扫，结果列表出现行。值为 0 也扫。这一行没有寄存器值，写「这一行没有寄存器值」。未闸停写「须闸停后才可扫」。未附加写「请先附加进程」。跟这个值仍打开 Dump。复制这个值仍只复制。跟到反汇、双击入表不改。手测 OK（随 G-T3-WALK · 2026-12-17）。仍欠：CE 结果格式。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-T3-WIDTH | T3 | 【ForgeLab】扫这个值按寄存器名选宽度：EAX/EIP 等 E* 用 4 字节（Dword），RAX/RIP 等 R* 用 8 字节（Qword）。扫描页宽度框跟着改。底栏一句「按 4 字节精确扫这个值」或「按 8 字节」。未闸停、未附加、不是寄存器行的拒绝句不改。手动改宽度再点开始扫描不改。手测 OK（随 G-T3-WALK · 2026-12-17）。仍欠：CE 结果格式、Byte/Word 寄存器。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-SCAN-PTRW | SCAN | 【ForgeLab】指针扫描按附加时的位数：x86 / Wow64 用 4 字节，x64 用 8 字节。底栏「按 4 字节扫指针」或「按 8 字节扫指针」。未附加仍「请先附加进程」。位数读不出写「看不出是 32 位还是 64 位」，不当成 8 字节。深度和偏移上限不改。手测 OK（2026-12-18）。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-TBL-TREE | TABLE | 【ForgeLab】地址表选中一行点「设分组」，底栏「结论：已设分组」，列表出现可折叠组头。点组头折叠或展开。组头上改值或跟表行写「请先选中表行」。没分组的行仍平铺。不做拖拽重排。手测 OK（2026-12-18）。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-T3-WALK | T3 | 【ForgeLab】层包：闸停后扫这个值，扫完写「扫到这些结果」或「没有扫到」，列表选中第一条。跟到反汇写「扫表跟到反汇」；双击或选中入表写「已入表」；跟表行写「地址表跟到反汇」。没选中写「请先选中结果」或「请先选中表行」。AOB 仍用原来的命中句。手测 OK（用户 2026-12-17「测试通过」· **子集 / 非 CE 扫表全集**）。仍欠：CE 结果格式、分组树 GUI。加厚 [fb-scan-core.md](fb-scan-core.md) · [fb-table-suite.md](fb-table-suite.md) |

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【ForgeLab】 | 地址表导出记路径全集 | 复刻子集 | 分组树 GUI · 非 novuslab 对话框仍后 |

_另见下方 FB 链接与归档 wave done 行_

### 已交付能力摘要（代码侧，待统一编译验证）

- 以 Wave2–4 落码与 FB 手测为准；细节见同目录 fb-*.md。
- 2026-12-15 结果「反选过滤」+ shown/total；见 [fb-scan-invert-filter.md](fb-scan-core.md)。
- 2026-12-15 地址表刷值加厚；见 [fb-table-refresh-values.md](fb-table-suite.md)。
- 2026-12-15 选中入表；见 [fb-scan-add-selected.md](fb-scan-core.md)。
- 2026-12-15 F-28 AOB 命中计数+限模块；见 [fb-aob-hit-count.md](fb-scan-core.md)。

## 待办

### 宿主对齐（可按缺口）

（扫表辅线；主路径已可用。队首不占调试对齐 · 见 [host-align-matrix](../arch/host-align-matrix.md)。）

### 挂起 · 壳面人话 / 导出路径（唤醒：宿主主路径缺口清空后）

| ID | 要点 |
|----|------|
| G-UX-SCAN-FORM | 【自有】左栏只露当前阶段扫型（未出结果=首扫项，有结果=再次项）；项名无「首扫·/再次·」；无教程条。类型写 Byte/Word/…；舍入只在 Float/Double 时出现。结果右键跟到反汇/复制这个值；地址表回车改值。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-UX-SCAN-TABLE | 【自有】扫描右栏：过滤框+过滤钮+列表+改值。细筛进过滤窗。表右键跟到反汇/复制描述。结果下无教程、无空按钮行。结果勾选「不含这些字」；没结果不占 0/0。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-UX-SCAN-HINT | 【自有】扫描类型/菜单 tooltip 去账本号；AOB/AA 窗标题人话。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-UX-SCAN-MENU | 【自有】扫描状态去「B ·」；扫描/地址表主项与过滤窗主勾选悬停人话；Dump/导出表窗标题人话。归档导出墙仍后。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-UX-TABLE-HINT | 【自有】地址表列表悬停去 D80；改值/冻/删补人话悬停；复制表行/再加入/粘贴址/设分组及常用冻·统计·折叠主项悬停人话。复合导出墙仍后。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-UX-FILTER-HINT | 【自有】地址表复合筛勾选悬停人话（冻/组/备注/指针组合），不写 D★；导出日志另存为标题只写「导出日志」。复合导出/复制址墙仍后。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) · [fb-log-conclusion-filter.md](fb-log-conclusion-filter.md) |
| G-UX-TABLE-LOG | 【自有】地址表常用批处理底栏人话：删冻/未冻、再加入、反转冻结、全折/全展、清分组/备注、删无备注/无分组、统计、粘贴备注/分组、复制冻/未冻/全表址与常用址、扫描结果计数；去 AddressTable/D★。复合指针筛选与导出墙仍后。待你编译。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-UX-DESC-HINT | 【自有】备注/分组址/挂子项/指针基·跟随悬停人话：设备注、粘贴·清备注、复制有无备注址、删无备注行、复制有无分组址、挂子项、指针基、指针跟随；去 D92/D93/D96/D118…。复合导出墙仍后。待你编译。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-UX-TABLE-PATH | 【自有】地址表首路径底栏去「AddressTable：」：加入/清空/刷新/写入/冻·解/全冻·全解/挂子项/指针入表·跟随、空表拒绝、存盘/加载；清空扫描结果同。复合筛选成功句顺带去前缀与账本号。导出 .CT/文本与 D255+ 指针标记墙仍后。编通待手测。加厚 [fb-table-suite.md](fb-table-suite.md) |
| G-UX-SCAN-LOG | 【自有】扫描工人底栏去「ScanWorker：」/novus_scan/widthIdx：首扫·再次·完成·取消·清空·指针/AOB/字符串/薄 AA。导出结果墙仍后。编通待手测。加厚 [fb-scan-core.md](fb-scan-core.md) |
| G-UX-SCAN-BAR | 【自有】扫描页顶功能栏常驻指针/AOB/字符串/AA + 清空/导出/统计；结果下选中入表/复制/跟到反汇；顶栏「扫描」平铺镜像、去「专项扫描」嵌套。待你编译。加厚 [fb-scan-core.md](fb-scan-core.md) |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。
