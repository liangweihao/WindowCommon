# M-BP · 断点与条件

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

Soft/HW/Mem、条件红字、双击编辑、筛选/导出、分栏、导入、命中计数

## 附件 / FB 文档

- [fb-bp-suite.md](fb-bp-suite.md)
- [fb-bp-enable-disable.md](fb-bp-suite.md)
- [fb-bp-hw-mem-enable.md](fb-bp-suite.md)

## 交叉引用

- M-TRACE（命中记录）
- M-CPU（下断/跟跳）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W2-231 | BP | 双击编辑条件 |
| W2-222 | BP | 红字条件行 |
| W2-223 | BP | 条件对话框复用 |
| W2-224 | BP | 粘贴条件 |
| W2-225 | BP | 清除条件 |
| W2-226 | BP | 分类型筛选 |
| W2-227 | BP | 导出条件 |
| W2-228 | BP | 校验条件 |
| W2-229 | BP | 统计 |
| W2-230 | BP | 帮助 |
| W3-301 | BP | 双击条件 |
| W3-302 | BP | 红字 |
| W3-303 | BP | 筛选 |
| W3-304 | BP | 粘贴 |
| W3-305 | BP | 清除 |
| W3-306 | BP | 导出 |
| W3-307 | BP | 校验 |
| W2-232 | BP | 红字条件行（去重并入） |
| W2-233 | BP | 条件对话框复用（去重并入） |
| W2-234 | BP | 粘贴条件（去重并入） |
| W2-235 | BP | 清除条件（去重并入） |
| W2-236 | BP | 分类型筛选（去重并入） |
| W2-237 | BP | 导出条件（去重并入） |
| W2-238 | BP | 校验条件（去重并入） |
| W3-311 | BP | 双击条件（去重并入） |
| W3-312 | BP | 红字（去重并入） |
| W3-313 | BP | 筛选（去重并入） |
| W3-314 | BP | 粘贴（去重并入） |
| W3-315 | BP | 清除（去重并入） |
| W3-316 | BP | 导出（去重并入） |
| W3-317 | BP | 校验（去重并入） |
| W3-318 | BP | 统计（去重并入） |
| W3-319 | BP | 帮助（去重并入） |
| W3-320 | BP | 回归（去重并入） |
| R-041 | BP | 条件就地编辑（双击/F2 改行 → 写条件） |
| R-042 | BP | 条件红字 |
| R-043 | BP | 条件校验 |
| R-044 | BP | 条件批量应用 |
| R-045 | BP | 条件清除 |
| R-046 | BP | Soft/HW/Mem 分栏（Tab） |
| R-047 | BP | 条件导出（导出行含条件） |
| R-048 | BP | 条件导入（0xADDR\|expr / 导出行） |
| R-049 | BP | 命中统计（hits=N） |
| R-050 | BP | 条件语法帮助 |
| R-521 | BP | Soft 禁用=卸 Titan 但留表 |
| R-522 | BP | Soft 启用=重新 SetBPX |
| R-523 | BP | 列表行标 `[禁用]` |
| R-524 | BP | 「禁用选中」按钮/菜单 |
| R-525 | BP | 「启用选中」按钮/菜单 |
| R-526 | BP | 多选批量启停 |
| R-527 | BP | 闸停可写才可操作 |
| R-528 | BP | 文档 |
| R-601 | BP | HW 禁用=卸硬件断但留表 |
| R-602 | BP | HW 启用=重新挂硬件断 |
| R-603 | BP | Mem 禁用=卸内存断但留表 |
| R-604 | BP | Mem 启用=重新挂内存断 |
| R-605 | BP | 列表行标 `[禁用]`（HW/Mem 同 Soft） |
| R-606 | BP | 「禁用选中」「启用选中」覆盖 HW/Mem |
| R-607 | BP | 多选混 Soft/HW/Mem 批量启停；闸停可写才可操作 |
| R-608 | BP | 文档对照 [fb-bp-hw-mem-enable.md](fb-bp-suite.md) |
| R-681 | BP | 有条件行琥珀着色 |
| R-682 | BP | 条件校验失败 `[条件错]` 红字+tooltip |
| R-683 | BP | Soft/HW/Mem 同行；`[禁用]` 灰优先 |
| R-684 | BP | 刷新列表着色不丢 |
| R-685 | BP | 行标 `[条件]` / `[条件错]` |
| R-686 | BP | 无条件默认色 |
| R-687 | BP | 本刀不做分组树 |
| R-688 | BP | 文档对照 [fb-bp-suite.md](fb-bp-suite.md) |
| R-791 | BP | 命中进闸时底栏结论带出条件表达式（有则） |
| R-792 | BP | 无条件命中仍只报址 |
| R-793 | BP | Soft/HW/Mem 同行 |
| R-794 | BP | 与 hits 刷新不打架 |
| R-795 | BP | 条件错时命中路径仍诚实 |
| R-796 | BP | 本刀不做日志断点面板 |
| R-797 | BP | 本刀不做分组树 |
| R-798 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 本批：就地编辑 · Soft/HW/Mem Tab · 批量应用 · 条件导入 · hits 计数。细节见 [fb-bp-suite.md](fb-bp-suite.md)。
- 2026-12-15 Soft 启停选中；见 [fb-bp-enable-disable.md](fb-bp-suite.md)。
- 2026-12-15 HW/Mem 启停选中；见 [fb-bp-hw-mem-enable.md](fb-bp-suite.md)。
- 2026-12-15 条件红字加厚（`[条件]`/`[条件错]` + 琥珀/红）；见 [fb-bp-suite.md](fb-bp-suite.md)。
- 2026-12-15 **编通待手测**：命中结论带条件 R-791～798。

### 已交付 · 本批加厚（编通待手测）

| ID | 域 | 要点 |
|----|----|------|
| R-851 | BP | 「清 hits」对选中 Soft/HW/Mem |
| R-852 | BP | 清后列表 hits=0 / 无标 |
| R-853 | BP | 闸停可写才可操作 |
| R-854 | BP | 无选中诚实提示 |
| R-855 | BP | 底栏结论：清了几条 |
| R-856 | BP | 与启停/条件不打架 |
| R-857 | BP | 本刀不做日志断点面板 |
| R-858 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：清 hits 选中 R-851～858。

| ID | 域 | 要点 |
|----|----|------|
| R-921 | BP | 断点列表「仅有 hits」勾选过滤 |
| R-922 | BP | 与「仅有条件」等可叠（AND） |
| R-923 | BP | 默认关 |
| R-924 | BP | 可见行/空过滤诚实 |
| R-925 | BP | Soft/HW/Mem Tab 同步 |
| R-926 | BP | 清 hits / 启停不回归 |
| R-927 | BP | 本刀不做日志断点面板 |
| R-928 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：仅有 hits 过滤 R-921～928。

| ID | 域 | 要点 |
|----|----|------|
| R-981 | BP | 断点列表「仅禁用」勾选过滤 |
| R-982 | BP | 与「仅有条件/hits」等可叠（AND） |
| R-983 | BP | 默认关 |
| R-984 | BP | 可见行/空过滤诚实 |
| R-985 | BP | Soft/HW/Mem Tab 同步 |
| R-986 | BP | 启停/清 hits 不回归 |
| R-987 | BP | 本刀不做日志断点面板 |
| R-988 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：仅禁用过滤 R-981～988。

| ID | 域 | 要点 |
|----|----|------|
| R-1061 | BP | 断点列表「仅启用」勾选过滤 |
| R-1062 | BP | 与「仅禁用」等可叠（AND；互斥仍可同时勾时结果空） |
| R-1063 | BP | 默认关 |
| R-1064 | BP | 可见行/空过滤诚实 |
| R-1065 | BP | Soft/HW/Mem Tab 同步 |
| R-1066 | BP | 启停/清 hits 不回归 |
| R-1067 | BP | 本刀不做日志断点面板 |
| R-1068 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：仅启用过滤 R-1061～1068。

| ID | 域 | 要点 |
|----|----|------|
| R-1191 | BP | 断点列表「仅条件错」勾选过滤 |
| R-1192 | BP | 与「仅有条件/禁用」等可叠（AND） |
| R-1193 | BP | 默认关 |
| R-1194 | BP | 可见行/空过滤诚实 |
| R-1195 | BP | Soft/HW/Mem Tab 同步 |
| R-1196 | BP | 启停/清 hits 不回归 |
| R-1197 | BP | 本刀不做日志断点面板 |
| R-1198 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：仅条件错过滤 R-1191～1198。

| ID | 域 | 要点 |
|----|----|------|
| R-1231 | BP | 断点列表导出记住上次路径（`bpsExport`） |
| R-1232 | BP | 空路径回落默认文件名 |
| R-1233 | BP | 失败不写坏路径 |
| R-1234 | BP | 与过滤勾选不打架（导出全量用户断点） |
| R-1235 | BP | 复制断点址不回归 |
| R-1236 | BP | 启停/清 hits 不回归 |
| R-1237 | BP | 本刀不做日志断点面板 |
| R-1238 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：断点导出记路径 R-1231～1238。

| ID | 域 | 要点 |
|----|----|------|
| R-1551 | BP | 条件导入记住上次路径（`bpCondImport`） |
| R-1552 | BP | 空路径允许空起步 |
| R-1553 | BP | 失败不写坏路径 |
| R-1554 | BP | 成功才写路径 |
| R-1555 | BP | 未调试诚实拒 |
| R-1556 | BP | 全量导出不回归 |
| R-1557 | BP | 本刀不做条件导出同键（可后置） |
| R-1558 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1581 | BP | Soft 断点导出记住上次路径（`bpsSoftExport`） |
| R-1582 | BP | 空路径回落默认文件名 |
| R-1583 | BP | 失败不写坏路径 |
| R-1584 | BP | 无 Soft 诚实拒 |
| R-1585 | BP | 与全量/`bpsExport` 分家 |
| R-1586 | BP | 启停 Soft 不回归 |
| R-1587 | BP | 本刀不做日志断点面板 |
| R-1588 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1591 | BP | HW 断点导出记住上次路径（`bpsHwExport`） |
| R-1592 | BP | 空路径回落默认文件名 |
| R-1593 | BP | 失败不写坏路径 |
| R-1594 | BP | 无 HW 诚实拒 |
| R-1595 | BP | 与 Soft/Mem 键分家 |
| R-1596 | BP | 启停 HW 不回归 |
| R-1597 | BP | 本刀不做日志断点面板 |
| R-1598 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1601 | BP | Mem 断点导出记住上次路径（`bpsMemExport`） |
| R-1602 | BP | 空路径回落默认文件名 |
| R-1603 | BP | 失败不写坏路径 |
| R-1604 | BP | 无 Mem 诚实拒 |
| R-1605 | BP | 与 Soft/HW 键分家 |
| R-1606 | BP | 启停 Mem 不回归 |
| R-1607 | BP | 本刀不做日志断点面板 |
| R-1608 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：条件导入 R-1551～1558 · Soft/HW/Mem 导出 R-1581～1608。

| ID | 域 | 要点 |
|----|----|------|
| R-1651 | BP | 无条件断点导出记住上次路径（`bpsUncondExport`） |
| R-1652 | BP | 空路径回落默认文件名 |
| R-1653 | BP | 失败不写坏路径 |
| R-1654 | BP | 无命中诚实拒 |
| R-1655 | BP | 与有条件/`bpsExport` 分家 |
| R-1656 | BP | 清条件不回归 |
| R-1657 | BP | 本刀不做日志断点面板 |
| R-1658 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1661 | BP | 有条件断点导出记住上次路径（`bpsCondExport`） |
| R-1662 | BP | 空路径回落默认文件名 |
| R-1663 | BP | 失败不写坏路径 |
| R-1664 | BP | 无命中诚实拒 |
| R-1665 | BP | 与无条件键分家 |
| R-1666 | BP | 条件红字不回归 |
| R-1667 | BP | 本刀不做日志断点面板 |
| R-1668 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1671 | BP | 工具「导出条件」接 `bpsCondExport`（与面板有条件导出同键） |
| R-1672 | BP | 空路径回落默认文件名 |
| R-1673 | BP | 失败不写坏路径 |
| R-1674 | BP | 与面板导出不打架 |
| R-1675 | BP | 条件导入键分家（`bpCondImport`） |
| R-1676 | BP | 复制条件不回归 |
| R-1677 | BP | 本刀不做条件格式对齐导入 |
| R-1678 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：无/有条件 BP 导出 + 工具同键 R-1651～1678。

| ID | 域 | 要点 |
|----|----|------|
| R-1701 | BP | Soft 有条件行导出记住上次路径（`bpsSoftCondExport`） |
| R-1702 | BP | 空路径回落默认文件名 |
| R-1703 | BP | 失败不写坏路径 |
| R-1704 | BP | 无命中诚实拒 |
| R-1705 | BP | 与 Soft 无条件/`bpsSoftExport` 分家 |
| R-1706 | BP | Soft 启停不回归 |
| R-1707 | BP | 本刀不做日志断点面板 |
| R-1708 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1711 | BP | Soft 无条件行导出记住上次路径（`bpsSoftUncondExport`） |
| R-1712 | BP | 空路径回落默认文件名 |
| R-1713 | BP | 失败不写坏路径 |
| R-1714 | BP | 无命中诚实拒 |
| R-1715 | BP | 与 Soft 有条件键分家 |
| R-1716 | BP | Soft 启停不回归 |
| R-1717 | BP | 本刀不做日志断点面板 |
| R-1718 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1721 | BP | HW 有条件行导出记住上次路径（`bpsHwCondExport`） |
| R-1722 | BP | 空路径回落默认文件名 |
| R-1723 | BP | 失败不写坏路径 |
| R-1724 | BP | 无命中诚实拒 |
| R-1725 | BP | 与 HW 无条件/`bpsHwExport` 分家 |
| R-1726 | BP | HW 启停不回归 |
| R-1727 | BP | 本刀不做日志断点面板 |
| R-1728 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1731 | BP | HW 无条件行导出记住上次路径（`bpsHwUncondExport`） |
| R-1732 | BP | 空路径回落默认文件名 |
| R-1733 | BP | 失败不写坏路径 |
| R-1734 | BP | 无命中诚实拒 |
| R-1735 | BP | 与 HW 有条件键分家 |
| R-1736 | BP | HW 启停不回归 |
| R-1737 | BP | 本刀不做日志断点面板 |
| R-1738 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1741 | BP | Mem 有条件行导出记住上次路径（`bpsMemCondExport`） |
| R-1742 | BP | 空路径回落默认文件名 |
| R-1743 | BP | 失败不写坏路径 |
| R-1744 | BP | 无命中诚实拒 |
| R-1745 | BP | 与 Mem 无条件/`bpsMemExport` 分家 |
| R-1746 | BP | Mem 启停不回归 |
| R-1747 | BP | 本刀不做日志断点面板 |
| R-1748 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1751 | BP | Mem 无条件行导出记住上次路径（`bpsMemUncondExport`） |
| R-1752 | BP | 空路径回落默认文件名 |
| R-1753 | BP | 失败不写坏路径 |
| R-1754 | BP | 无命中诚实拒 |
| R-1755 | BP | 与 Mem 有条件键分家 |
| R-1756 | BP | Mem 启停不回归 |
| R-1757 | BP | 本刀不做日志断点面板 |
| R-1758 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1761 | BP | Soft 断点址导出记住上次路径（`bpsSoftAddrsExport`） |
| R-1762 | BP | 空路径回落默认文件名 |
| R-1763 | BP | 失败不写坏路径 |
| R-1764 | BP | 无命中诚实拒 |
| R-1765 | BP | 与 Soft 行/`bpsSoftExport` 分家 |
| R-1766 | BP | Soft 启停不回归 |
| R-1767 | BP | 本刀不做日志断点面板 |
| R-1768 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：Soft/HW/Mem 有无条件行 + Soft 址导出路径 R-1701～1768。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 Soft/HW/Mem 条件/无条件与址导出 | 复刻子集 | 日志断点面板 / 完整条件格式导入 |

| ID | 域 | 要点 |
|----|----|------|
| R-1771 | BP | HW 断点址导出记住上次路径（`bpsHwAddrsExport`） |
| R-1772 | BP | 空路径回落默认文件名 |
| R-1773 | BP | 失败不写坏路径 |
| R-1774 | BP | 无命中诚实拒 |
| R-1775 | BP | 与 Soft/Mem 址键分家 |
| R-1776 | BP | HW 启停不回归 |
| R-1777 | BP | 本刀不做日志断点面板 |
| R-1778 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1781 | BP | Mem 断点址导出记住上次路径（`bpsMemAddrsExport`） |
| R-1782 | BP | 空路径回落默认文件名 |
| R-1783 | BP | 失败不写坏路径 |
| R-1784 | BP | 无命中诚实拒 |
| R-1785 | BP | 与 Soft/HW 址键分家 |
| R-1786 | BP | Mem 启停不回归 |
| R-1787 | BP | 本刀不做日志断点面板 |
| R-1788 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1791 | BP | Soft 无条件址导出记住上次路径（`bpsSoftUncondAddrsExport`） |
| R-1792 | BP | 空路径回落默认文件名 |
| R-1793 | BP | 失败不写坏路径 |
| R-1794 | BP | 无命中诚实拒 |
| R-1795 | BP | 与 Soft 有条件址/行键分家 |
| R-1796 | BP | Soft 启停不回归 |
| R-1797 | BP | 本刀不做日志断点面板 |
| R-1798 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1801 | BP | HW 无条件址导出记住上次路径（`bpsHwUncondAddrsExport`） |
| R-1802 | BP | 空路径回落默认文件名 |
| R-1803 | BP | 失败不写坏路径 |
| R-1804 | BP | 无命中诚实拒 |
| R-1805 | BP | 与 HW 有条件址/行键分家 |
| R-1806 | BP | HW 启停不回归 |
| R-1807 | BP | 本刀不做日志断点面板 |
| R-1808 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1811 | BP | Mem 无条件址导出记住上次路径（`bpsMemUncondAddrsExport`） |
| R-1812 | BP | 空路径回落默认文件名 |
| R-1813 | BP | 失败不写坏路径 |
| R-1814 | BP | 无命中诚实拒 |
| R-1815 | BP | 与 Mem 有条件址/行键分家 |
| R-1816 | BP | Mem 启停不回归 |
| R-1817 | BP | 本刀不做日志断点面板 |
| R-1818 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1821 | BP | Soft 有条件址导出记住上次路径（`bpsSoftCondAddrsExport`） |
| R-1822 | BP | 空路径回落默认文件名 |
| R-1823 | BP | 失败不写坏路径 |
| R-1824 | BP | 无命中诚实拒 |
| R-1825 | BP | 与 Soft 无条件址键分家 |
| R-1826 | BP | Soft 启停不回归 |
| R-1827 | BP | 本刀不做日志断点面板 |
| R-1828 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1831 | BP | HW 有条件址导出记住上次路径（`bpsHwCondAddrsExport`） |
| R-1832 | BP | 空路径回落默认文件名 |
| R-1833 | BP | 失败不写坏路径 |
| R-1834 | BP | 无命中诚实拒 |
| R-1835 | BP | 与 HW 无条件址键分家 |
| R-1836 | BP | HW 启停不回归 |
| R-1837 | BP | 本刀不做日志断点面板 |
| R-1838 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1841 | BP | Mem 有条件址导出记住上次路径（`bpsMemCondAddrsExport`） |
| R-1842 | BP | 空路径回落默认文件名 |
| R-1843 | BP | 失败不写坏路径 |
| R-1844 | BP | 无命中诚实拒 |
| R-1845 | BP | 与 Mem 无条件址键分家 |
| R-1846 | BP | Mem 启停不回归 |
| R-1847 | BP | 本刀不做日志断点面板 |
| R-1848 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：HW/Mem 全量址 + Soft/HW/Mem 有无条件址导出路径 R-1771～1848。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 Soft/HW/Mem 断点址导出 | 复刻子集 | 日志断点面板 / multi 过滤址导出仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-1851 | BP | Soft 条件导出记住上次路径（`bpsSoftConditionsExport`） |
| R-1852 | BP | 空路径回落默认文件名 |
| R-1853 | BP | 失败不写坏路径 |
| R-1854 | BP | 无命中诚实拒 |
| R-1855 | BP | 与 HW/Mem 条件键分家 |
| R-1856 | BP | Soft 启停不回归 |
| R-1857 | BP | 本刀不做日志断点面板 |
| R-1858 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1861 | BP | HW 条件导出记住上次路径（`bpsHwConditionsExport`） |
| R-1862 | BP | 空路径回落默认文件名 |
| R-1863 | BP | 失败不写坏路径 |
| R-1864 | BP | 无命中诚实拒 |
| R-1865 | BP | 与 Soft/Mem 条件键分家 |
| R-1866 | BP | HW 启停不回归 |
| R-1867 | BP | 本刀不做日志断点面板 |
| R-1868 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1871 | BP | Mem 条件导出记住上次路径（`bpsMemConditionsExport`） |
| R-1872 | BP | 空路径回落默认文件名 |
| R-1873 | BP | 失败不写坏路径 |
| R-1874 | BP | 无命中诚实拒 |
| R-1875 | BP | 与 Soft/HW 条件键分家 |
| R-1876 | BP | Mem 启停不回归 |
| R-1877 | BP | 本刀不做日志断点面板 |
| R-1878 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1881 | BP | Soft 条件带址导出记住上次路径（`bpsSoftCondAddrPairsExport`） |
| R-1882 | BP | 空路径回落默认文件名 |
| R-1883 | BP | 失败不写坏路径 |
| R-1884 | BP | 无命中诚实拒 |
| R-1885 | BP | 与 Soft 条件/行键分家 |
| R-1886 | BP | Soft 启停不回归 |
| R-1887 | BP | 本刀不做日志断点面板 |
| R-1888 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1891 | BP | HW 条件带址导出记住上次路径（`bpsHwCondAddrPairsExport`） |
| R-1892 | BP | 空路径回落默认文件名 |
| R-1893 | BP | 失败不写坏路径 |
| R-1894 | BP | 无命中诚实拒 |
| R-1895 | BP | 与 HW 条件/行键分家 |
| R-1896 | BP | HW 启停不回归 |
| R-1897 | BP | 本刀不做日志断点面板 |
| R-1898 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1901 | BP | Mem 条件带址导出记住上次路径（`bpsMemCondAddrPairsExport`） |
| R-1902 | BP | 空路径回落默认文件名 |
| R-1903 | BP | 失败不写坏路径 |
| R-1904 | BP | 无命中诚实拒 |
| R-1905 | BP | 与 Mem 条件/行键分家 |
| R-1906 | BP | Mem 启停不回归 |
| R-1907 | BP | 本刀不做日志断点面板 |
| R-1908 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1911 | BP | Soft 有址行导出记住上次路径（`bpsSoftWithAddrExport`） |
| R-1912 | BP | 空路径回落默认文件名 |
| R-1913 | BP | 失败不写坏路径 |
| R-1914 | BP | 无命中诚实拒 |
| R-1915 | BP | 与 Soft 无址/全量行键分家 |
| R-1916 | BP | Soft 启停不回归 |
| R-1917 | BP | 本刀不做日志断点面板 |
| R-1918 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1921 | BP | HW 有址行导出记住上次路径（`bpsHwWithAddrExport`） |
| R-1922 | BP | 空路径回落默认文件名 |
| R-1923 | BP | 失败不写坏路径 |
| R-1924 | BP | 无命中诚实拒 |
| R-1925 | BP | 与 HW 无址/全量行键分家 |
| R-1926 | BP | HW 启停不回归 |
| R-1927 | BP | 本刀不做日志断点面板 |
| R-1928 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：Soft/HW/Mem 条件·条件带址·Soft/HW 有址行导出路径 R-1851～1928。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 条件文本/带址对/有址行导出 | 复刻子集 | Mem 有址/无址行 · 日志断点面板仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-1931 | BP | Mem 有址行导出记住上次路径（`bpsMemWithAddrExport`） |
| R-1932 | BP | 空路径回落默认文件名 |
| R-1933 | BP | 失败不写坏路径 |
| R-1934 | BP | 无命中诚实拒 |
| R-1935 | BP | 与 Soft/HW 有址键分家 |
| R-1936 | BP | Mem 启停不回归 |
| R-1937 | BP | 本刀不做日志断点面板 |
| R-1938 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1941 | BP | Soft 无址行导出记住上次路径（`bpsSoftNoAddrExport`） |
| R-1942 | BP | 空路径回落默认文件名 |
| R-1943 | BP | 失败不写坏路径 |
| R-1944 | BP | 无命中诚实拒 |
| R-1945 | BP | 与 Soft 有址键分家 |
| R-1946 | BP | Soft 启停不回归 |
| R-1947 | BP | 本刀不做日志断点面板 |
| R-1948 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1951 | BP | HW 无址行导出记住上次路径（`bpsHwNoAddrExport`） |
| R-1952 | BP | 空路径回落默认文件名 |
| R-1953 | BP | 失败不写坏路径 |
| R-1954 | BP | 无命中诚实拒 |
| R-1955 | BP | 与 HW 有址键分家 |
| R-1956 | BP | HW 启停不回归 |
| R-1957 | BP | 本刀不做日志断点面板 |
| R-1958 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-1961 | BP | Mem 无址行导出记住上次路径（`bpsMemNoAddrExport`） |
| R-1962 | BP | 空路径回落默认文件名 |
| R-1963 | BP | 失败不写坏路径 |
| R-1964 | BP | 无命中诚实拒 |
| R-1965 | BP | 与 Mem 有址键分家 |
| R-1966 | BP | Mem 启停不回归 |
| R-1967 | BP | 本刀不做日志断点面板 |
| R-1968 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：Mem 有址 + Soft/HW/Mem 无址行导出路径 R-1931～1968。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 有址/无址行导出 | 复刻子集 | 日志断点面板仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2171 | BP | Soft 按址行导出记住上次路径（`bpsSoftByMultiExport`） |
| R-2172 | BP | 空路径回落默认文件名 |
| R-2173 | BP | 失败不写坏路径 |
| R-2174 | BP | 无命中诚实拒 |
| R-2175 | BP | 与 Soft 全量行键分家 |
| R-2176 | BP | Soft 启停不回归 |
| R-2177 | BP | 本刀不做日志断点面板 |
| R-2178 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2181 | BP | HW 按址行导出记住上次路径（`bpsHwByMultiExport`） |
| R-2182 | BP | 空路径回落默认文件名 |
| R-2183 | BP | 失败不写坏路径 |
| R-2184 | BP | 无命中诚实拒 |
| R-2185 | BP | 与 HW 全量行键分家 |
| R-2186 | BP | HW 启停不回归 |
| R-2187 | BP | 本刀不做日志断点面板 |
| R-2188 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2191 | BP | Mem 按址行导出记住上次路径（`bpsMemByMultiExport`） |
| R-2192 | BP | 空路径回落默认文件名 |
| R-2193 | BP | 失败不写坏路径 |
| R-2194 | BP | 无命中诚实拒 |
| R-2195 | BP | 与 Mem 全量行键分家 |
| R-2196 | BP | Mem 启停不回归 |
| R-2197 | BP | 本刀不做日志断点面板 |
| R-2198 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2201 | BP | Soft 按址址导出记住上次路径（`bpsSoftAddrsByMultiExport`） |
| R-2202 | BP | 空路径回落默认文件名 |
| R-2203 | BP | 失败不写坏路径 |
| R-2204 | BP | 无命中诚实拒 |
| R-2205 | BP | 与 Soft 按址行键分家 |
| R-2206 | BP | Soft 启停不回归 |
| R-2207 | BP | 本刀不做日志断点面板 |
| R-2208 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2211 | BP | HW 按址址导出记住上次路径（`bpsHwAddrsByMultiExport`） |
| R-2212 | BP | 空路径回落默认文件名 |
| R-2213 | BP | 失败不写坏路径 |
| R-2214 | BP | 无命中诚实拒 |
| R-2215 | BP | 与 HW 按址行键分家 |
| R-2216 | BP | HW 启停不回归 |
| R-2217 | BP | 本刀不做日志断点面板 |
| R-2218 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2221 | BP | Mem 按址址导出记住上次路径（`bpsMemAddrsByMultiExport`） |
| R-2222 | BP | 空路径回落默认文件名 |
| R-2223 | BP | 失败不写坏路径 |
| R-2224 | BP | 无命中诚实拒 |
| R-2225 | BP | 与 Mem 按址行键分家 |
| R-2226 | BP | Mem 启停不回归 |
| R-2227 | BP | 本刀不做日志断点面板 |
| R-2228 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2231 | BP | HW-W 按址行导出记住上次路径（`bpsHwWByMultiExport`） |
| R-2232 | BP | 空路径回落默认文件名 |
| R-2233 | BP | 失败不写坏路径 |
| R-2234 | BP | 无命中诚实拒 |
| R-2235 | BP | 与 HW 按址行键分家 |
| R-2236 | BP | HW 启停不回归 |
| R-2237 | BP | 本刀不做日志断点面板 |
| R-2238 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2241 | BP | Mem-R 按址行导出记住上次路径（`bpsMemRByMultiExport`） |
| R-2242 | BP | 空路径回落默认文件名 |
| R-2243 | BP | 失败不写坏路径 |
| R-2244 | BP | 无命中诚实拒 |
| R-2245 | BP | 与 Mem 按址行键分家 |
| R-2246 | BP | Mem 启停不回归 |
| R-2247 | BP | 本刀不做日志断点面板 |
| R-2248 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：Soft/HW/Mem 按址行·址 + HW-W/Mem-R 按址行导出路径 R-2171～2248。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 剪贴板多址过滤导出 | 复刻子集 | Mem-X 按址 · 日志断点面板仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2251 | BP | Mem-X 按址行导出记住上次路径（`bpsMemXByMultiExport`） |
| R-2252 | BP | 空路径回落默认文件名 |
| R-2253 | BP | 失败不写坏路径 |
| R-2254 | BP | 无命中诚实拒 |
| R-2255 | BP | 与 Mem-R 按址键分家 |
| R-2256 | BP | Mem 启停不回归 |
| R-2257 | BP | 本刀不做日志断点面板 |
| R-2258 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2261 | BP | Soft 有条件按址导出记住上次路径（`bpsSoftCondByMultiExport`） |
| R-2262 | BP | 空路径回落默认文件名 |
| R-2263 | BP | 失败不写坏路径 |
| R-2264 | BP | 无命中诚实拒 |
| R-2265 | BP | 与 Soft 按址行键分家 |
| R-2266 | BP | Soft 启停不回归 |
| R-2267 | BP | 本刀不做日志断点面板 |
| R-2268 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2271 | BP | HW 有条件按址导出记住上次路径（`bpsHwCondByMultiExport`） |
| R-2272 | BP | 空路径回落默认文件名 |
| R-2273 | BP | 失败不写坏路径 |
| R-2274 | BP | 无命中诚实拒 |
| R-2275 | BP | 与 HW 按址行键分家 |
| R-2276 | BP | HW 启停不回归 |
| R-2277 | BP | 本刀不做日志断点面板 |
| R-2278 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2281 | BP | Mem 有条件按址导出记住上次路径（`bpsMemCondByMultiExport`） |
| R-2282 | BP | 空路径回落默认文件名 |
| R-2283 | BP | 失败不写坏路径 |
| R-2284 | BP | 无命中诚实拒 |
| R-2285 | BP | 与 Mem 按址行键分家 |
| R-2286 | BP | Mem 启停不回归 |
| R-2287 | BP | 本刀不做日志断点面板 |
| R-2288 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2291 | BP | Soft 无条件按址导出记住上次路径（`bpsSoftUncondByMultiExport`） |
| R-2292 | BP | 空路径回落默认文件名 |
| R-2293 | BP | 失败不写坏路径 |
| R-2294 | BP | 无命中诚实拒 |
| R-2295 | BP | 与 Soft 有条件按址键分家 |
| R-2296 | BP | Soft 启停不回归 |
| R-2297 | BP | 本刀不做日志断点面板 |
| R-2298 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2301 | BP | HW 无条件按址导出记住上次路径（`bpsHwUncondByMultiExport`） |
| R-2302 | BP | 空路径回落默认文件名 |
| R-2303 | BP | 失败不写坏路径 |
| R-2304 | BP | 无命中诚实拒 |
| R-2305 | BP | 与 HW 有条件按址键分家 |
| R-2306 | BP | HW 启停不回归 |
| R-2307 | BP | 本刀不做日志断点面板 |
| R-2308 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2311 | BP | Mem 无条件按址导出记住上次路径（`bpsMemUncondByMultiExport`） |
| R-2312 | BP | 空路径回落默认文件名 |
| R-2313 | BP | 失败不写坏路径 |
| R-2314 | BP | 无命中诚实拒 |
| R-2315 | BP | 与 Mem 有条件按址键分家 |
| R-2316 | BP | Mem 启停不回归 |
| R-2317 | BP | 本刀不做日志断点面板 |
| R-2318 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2321 | BP | HW-W 有条件按址导出记住上次路径（`bpsHwWCondByMultiExport`） |
| R-2322 | BP | 空路径回落默认文件名 |
| R-2323 | BP | 失败不写坏路径 |
| R-2324 | BP | 无命中诚实拒 |
| R-2325 | BP | 与 HW-W 按址行键分家 |
| R-2326 | BP | HW 启停不回归 |
| R-2327 | BP | 本刀不做日志断点面板 |
| R-2328 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：Mem-X + Soft/HW/Mem 有无条件按址 + HW-W 有条件按址导出路径 R-2251～2328。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 剪贴板多址×条件过滤导出 | 复刻子集 | Mem-R/Mem-X 条件按址 · 日志断点面板仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2331 | BP | Mem-R 有条件按址导出记住上次路径（`bpsMemRCondByMultiExport`） |
| R-2332 | BP | 空路径回落默认文件名 |
| R-2333 | BP | 失败不写坏路径 |
| R-2334 | BP | 无命中诚实拒 |
| R-2335 | BP | 与 Mem-X 有条件按址键分家 |
| R-2336 | BP | Mem 启停不回归 |
| R-2337 | BP | 本刀不做日志断点面板 |
| R-2338 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2341 | BP | Mem-X 有条件按址导出记住上次路径（`bpsMemXCondByMultiExport`） |
| R-2342 | BP | 空路径回落默认文件名 |
| R-2343 | BP | 失败不写坏路径 |
| R-2344 | BP | 无命中诚实拒 |
| R-2345 | BP | 与 Mem-R 有条件按址键分家 |
| R-2346 | BP | Mem 启停不回归 |
| R-2347 | BP | 本刀不做日志断点面板 |
| R-2348 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2351 | BP | Soft 有条件址按址导出记住上次路径（`bpsSoftCondAddrsByMultiExport`） |
| R-2352 | BP | 空路径回落默认文件名 |
| R-2353 | BP | 失败不写坏路径 |
| R-2354 | BP | 无命中诚实拒 |
| R-2355 | BP | 与 Soft 有条件按址行键分家 |
| R-2356 | BP | Soft 启停不回归 |
| R-2357 | BP | 本刀不做日志断点面板 |
| R-2358 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2361 | BP | HW 有条件址按址导出记住上次路径（`bpsHwCondAddrsByMultiExport`） |
| R-2362 | BP | 空路径回落默认文件名 |
| R-2363 | BP | 失败不写坏路径 |
| R-2364 | BP | 无命中诚实拒 |
| R-2365 | BP | 与 HW 有条件按址行键分家 |
| R-2366 | BP | HW 启停不回归 |
| R-2367 | BP | 本刀不做日志断点面板 |
| R-2368 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2371 | BP | Mem 有条件址按址导出记住上次路径（`bpsMemCondAddrsByMultiExport`） |
| R-2372 | BP | 空路径回落默认文件名 |
| R-2373 | BP | 失败不写坏路径 |
| R-2374 | BP | 无命中诚实拒 |
| R-2375 | BP | 与 Mem 有条件按址行键分家 |
| R-2376 | BP | Mem 启停不回归 |
| R-2377 | BP | 本刀不做日志断点面板 |
| R-2378 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2381 | BP | Soft 无条件址按址导出记住上次路径（`bpsSoftUncondAddrsByMultiExport`） |
| R-2382 | BP | 空路径回落默认文件名 |
| R-2383 | BP | 失败不写坏路径 |
| R-2384 | BP | 无命中诚实拒 |
| R-2385 | BP | 与 Soft 有条件址键分家 |
| R-2386 | BP | Soft 启停不回归 |
| R-2387 | BP | 本刀不做日志断点面板 |
| R-2388 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2391 | BP | HW 无条件址按址导出记住上次路径（`bpsHwUncondAddrsByMultiExport`） |
| R-2392 | BP | 空路径回落默认文件名 |
| R-2393 | BP | 失败不写坏路径 |
| R-2394 | BP | 无命中诚实拒 |
| R-2395 | BP | 与 HW 有条件址键分家 |
| R-2396 | BP | HW 启停不回归 |
| R-2397 | BP | 本刀不做日志断点面板 |
| R-2398 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2401 | BP | Mem 无条件址按址导出记住上次路径（`bpsMemUncondAddrsByMultiExport`） |
| R-2402 | BP | 空路径回落默认文件名 |
| R-2403 | BP | 失败不写坏路径 |
| R-2404 | BP | 无命中诚实拒 |
| R-2405 | BP | 与 Mem 有条件址键分家 |
| R-2406 | BP | Mem 启停不回归 |
| R-2407 | BP | 本刀不做日志断点面板 |
| R-2408 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-15 **编通待手测**：Mem-R/Mem-X 有条件按址 + Soft/HW/Mem 有无条件址按址导出路径 R-2331～2408。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 剪贴板多址×条件址导出 | 复刻子集 | 条件行对按址 · 日志断点面板仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2411 | BP | Soft 有条件行对按址导出记住上次路径（`bpsSoftCondPairsByMultiExport`） |
| R-2412 | BP | 空路径回落默认文件名 |
| R-2413 | BP | 失败不写坏路径 |
| R-2414 | BP | 无命中诚实拒 |
| R-2415 | BP | 与 Soft 有条件址键分家 |
| R-2416 | BP | Soft 启停不回归 |
| R-2417 | BP | 本刀不做日志断点面板 |
| R-2418 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2421 | BP | HW 有条件行对按址导出记住上次路径（`bpsHwCondPairsByMultiExport`） |
| R-2422 | BP | 空路径回落默认文件名 |
| R-2423 | BP | 失败不写坏路径 |
| R-2424 | BP | 无命中诚实拒 |
| R-2425 | BP | 与 HW 有条件址键分家 |
| R-2426 | BP | HW 启停不回归 |
| R-2427 | BP | 本刀不做日志断点面板 |
| R-2428 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2431 | BP | Mem 有条件行对按址导出记住上次路径（`bpsMemCondPairsByMultiExport`） |
| R-2432 | BP | 空路径回落默认文件名 |
| R-2433 | BP | 失败不写坏路径 |
| R-2434 | BP | 无命中诚实拒 |
| R-2435 | BP | 与 Mem 有条件址键分家 |
| R-2436 | BP | Mem 启停不回归 |
| R-2437 | BP | 本刀不做日志断点面板 |
| R-2438 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2441 | BP | HW-W 有条件行对按址导出记住上次路径（`bpsHwWCondPairsByMultiExport`） |
| R-2442 | BP | 空路径回落默认文件名 |
| R-2443 | BP | 失败不写坏路径 |
| R-2444 | BP | 无命中诚实拒 |
| R-2445 | BP | 与 HW-W 有条件按址键分家 |
| R-2446 | BP | HW 启停不回归 |
| R-2447 | BP | 本刀不做日志断点面板 |
| R-2448 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2451 | BP | Mem-R 有条件行对按址导出记住上次路径（`bpsMemRCondPairsByMultiExport`） |
| R-2452 | BP | 空路径回落默认文件名 |
| R-2453 | BP | 失败不写坏路径 |
| R-2454 | BP | 无命中诚实拒 |
| R-2455 | BP | 与 Mem-R 有条件按址键分家 |
| R-2456 | BP | Mem 启停不回归 |
| R-2457 | BP | 本刀不做日志断点面板 |
| R-2458 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2461 | BP | Mem-X 有条件行对按址导出记住上次路径（`bpsMemXCondPairsByMultiExport`） |
| R-2462 | BP | 空路径回落默认文件名 |
| R-2463 | BP | 失败不写坏路径 |
| R-2464 | BP | 无命中诚实拒 |
| R-2465 | BP | 与 Mem-X 有条件按址键分家 |
| R-2466 | BP | Mem 启停不回归 |
| R-2467 | BP | 本刀不做日志断点面板 |
| R-2468 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2471 | BP | Soft 无条件行对按址导出记住上次路径（`bpsSoftUncondPairsByMultiExport`） |
| R-2472 | BP | 空路径回落默认文件名 |
| R-2473 | BP | 失败不写坏路径 |
| R-2474 | BP | 无命中诚实拒 |
| R-2475 | BP | 与 Soft 有条件行对键分家 |
| R-2476 | BP | Soft 启停不回归 |
| R-2477 | BP | 本刀不做日志断点面板 |
| R-2478 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2481 | BP | HW 无条件行对按址导出记住上次路径（`bpsHwUncondPairsByMultiExport`） |
| R-2482 | BP | 空路径回落默认文件名 |
| R-2483 | BP | 失败不写坏路径 |
| R-2484 | BP | 无命中诚实拒 |
| R-2485 | BP | 与 HW 有条件行对键分家 |
| R-2486 | BP | HW 启停不回归 |
| R-2487 | BP | 本刀不做日志断点面板 |
| R-2488 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-16 **编通待手测**：Soft/HW/Mem/HW-W/Mem-R/Mem-X 有条件行对 + Soft/HW 无条件行对按址导出路径 R-2411～2488。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 剪贴板多址×条件行对导出 | 复刻子集 | Mem 无条件行对按址 · 日志断点面板仍后 |

| ID | 域 | 要点 |
|----|----|------|
| R-2491 | BP | Mem 无条件行对按址导出记住上次路径（`bpsMemUncondPairsByMultiExport`） |
| R-2492 | BP | 空路径回落默认文件名 |
| R-2493 | BP | 失败不写坏路径 |
| R-2494 | BP | 无命中诚实拒 |
| R-2495 | BP | 与 Mem 有条件行对键分家 |
| R-2496 | BP | Mem 启停不回归 |
| R-2497 | BP | 本刀不做日志断点面板 |
| R-2498 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2501 | BP | HW-W 无条件址按址导出记住上次路径（`bpsHwWUncondAddrsByMultiExport`） |
| R-2502 | BP | 空路径回落默认文件名 |
| R-2503 | BP | 失败不写坏路径 |
| R-2504 | BP | 无命中诚实拒 |
| R-2505 | BP | 与 HW-W 有条件址键分家 |
| R-2506 | BP | HW 启停不回归 |
| R-2507 | BP | 本刀不做日志断点面板 |
| R-2508 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2511 | BP | Mem-R 无条件址按址导出记住上次路径（`bpsMemRUncondAddrsByMultiExport`） |
| R-2512 | BP | 空路径回落默认文件名 |
| R-2513 | BP | 失败不写坏路径 |
| R-2514 | BP | 无命中诚实拒 |
| R-2515 | BP | 与 Mem-R 有条件址键分家 |
| R-2516 | BP | Mem 启停不回归 |
| R-2517 | BP | 本刀不做日志断点面板 |
| R-2518 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2521 | BP | Mem-X 无条件址按址导出记住上次路径（`bpsMemXUncondAddrsByMultiExport`） |
| R-2522 | BP | 空路径回落默认文件名 |
| R-2523 | BP | 失败不写坏路径 |
| R-2524 | BP | 无命中诚实拒 |
| R-2525 | BP | 与 Mem-X 有条件址键分家 |
| R-2526 | BP | Mem 启停不回归 |
| R-2527 | BP | 本刀不做日志断点面板 |
| R-2528 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2531 | BP | HW-W 无条件行对按址导出记住上次路径（`bpsHwWUncondPairsByMultiExport`） |
| R-2532 | BP | 空路径回落默认文件名 |
| R-2533 | BP | 失败不写坏路径 |
| R-2534 | BP | 无命中诚实拒 |
| R-2535 | BP | 与 HW-W 无条件址键分家 |
| R-2536 | BP | HW 启停不回归 |
| R-2537 | BP | 本刀不做日志断点面板 |
| R-2538 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2541 | BP | Mem-R 无条件行对按址导出记住上次路径（`bpsMemRUncondPairsByMultiExport`） |
| R-2542 | BP | 空路径回落默认文件名 |
| R-2543 | BP | 失败不写坏路径 |
| R-2544 | BP | 无命中诚实拒 |
| R-2545 | BP | 与 Mem-R 无条件址键分家 |
| R-2546 | BP | Mem 启停不回归 |
| R-2547 | BP | 本刀不做日志断点面板 |
| R-2548 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| R-2551 | BP | Mem-X 无条件行对按址导出记住上次路径（`bpsMemXUncondPairsByMultiExport`） |
| R-2552 | BP | 空路径回落默认文件名 |
| R-2553 | BP | 失败不写坏路径 |
| R-2554 | BP | 无命中诚实拒 |
| R-2555 | BP | 与 Mem-X 无条件址键分家 |
| R-2556 | BP | Mem 启停不回归 |
| R-2557 | BP | 本刀不做日志断点面板 |
| R-2558 | BP | 加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-LOG | BP | 【NovusDbg】日志断点：菜单/反汇可下，命中写底栏不闸停，列表 `[日志]`，选中见命中次数。编通待手测。仍欠：模板库、图表、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-MSG | BP | 【NovusDbg】日志断点一句留言：选中 `[日志]` 可写一句话，命中底栏带这句话和次数；空句仍用默认命中行。编通待手测。仍欠：模板库、独立图表、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-REUSE | BP | 【NovusDbg】日志留言可记下再套到另一条 `[日志]` 行。命中用这句话和该条自己的次数。编通待手测。仍欠：命名模板库、独立图表、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-BAR | BP | 【NovusDbg】日志断点命中条：列表下同时看见每条 `[日志]` 的地址、次数和格子。点一行选中上面同一条。编通待手测。仍欠：命名模板库、独立图表窗、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-ZERO | BP | 【NovusDbg】清零日志次数：选中一条 `[日志]` 点「清零次数」，这一条变 0，格子空掉，留言和断点还在。不是日志断点就拒绝。编通待手测。仍欠：命名模板库、独立图表窗、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-GOTO | BP | 【NovusDbg】跟到断点：闸停后选中断点行，点「跟到断点」，反汇跟到这一条的地址。没选中写「请先选中断点」。这一行没有地址就拒绝。双击仍改条件。断点不删不改。待你编译。仍欠：命名模板库、独立图表窗、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-HITS | BP | 【NovusDbg】复制命中：选中一条断点，点「复制命中」，剪贴板只有命中次数。行上没有 hits= 时复制 0。没选中写「请先选中断点」。次数读坏了写「这一行还没有命中」。不清零，不跟地址。未闸停也能点。待你编译。仍欠：命名模板库、独立图表窗、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-T1-HIT | T1 | 【NovusDbg】断点停住后，列表选中地址等于当前指令的那一条，底栏写「结论：命中这一条断点」。被过滤挡住时写「这一条被过滤挡住了」，不选别的行。步过停在没有断点的地址上不选中、不说命中。日志断点和禁用行不选。删选中仍删当前选中。手测 OK（随 G-T1-WALK · 2026-12-17）。仍欠：分组树、按命中排序。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-T1-WALK | T1 | 【NovusDbg】层包：软件断点能下、能停、知道是哪一个、能删。Soft@行 / Soft@CIP 成功写「已下这一条断点」；命中闸停后列表选中该条，只写「命中这一条断点」；删选中写「已删这一条断点」。没有地址、没选中、未调试拒绝。过滤挡住仍写「这一条被过滤挡住了」。HW/Mem/日志/分组不进本层。手测 OK（用户 2026-12-17「通了」· **子集 / 非宿主断点全集**）。仍欠：HW/Mem 层、分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-EVENT | BP | 【NovusDbg】调试事件停（DLL/线程/ODS）+ HW读（READWRITE）。手测 OK（2026-12-19）。仍欠：异常过滤表、入口/TLS → **G-BP-EXCEPT**。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-MARK | BP | 【自有】反汇状态列断点标记：有断点的行标 `●`，禁用标 `○`（粉/暗）。下/删/启停断点后立刻刷新。与 CIP `>>`、跟跳 `◇` 可同列并存。待你编译。仍欠：分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |

- 2026-12-22 **待你编译**：G-BP-MARK（反汇行断点 ●/○）。
- 2026-12-19 **手测 OK**：G-BP-EVENT。
- 2026-12-16 **编通待手测**：Mem 无条件行对 + HW-W/Mem-R/Mem-X 无条件址·行对按址导出路径 R-2491～2558。
- 2026-12-16 **编通待手测**：G-BP-ZERO。
- 2026-12-17 **待你编译**：G-BP-GOTO。
- 2026-12-17 **待你编译**：G-BP-HITS。
- 2026-12-17 **手测 OK**：G-T1-HIT（随层包）。
- 2026-12-17 **手测 OK**：G-T1-WALK（用户「通了」）。
- 2026-12-18 **待你编译**：G-UX-BP-HINT。
- 2026-12-18 **待你编译**：G-UX-COND-HINT。
- 2026-12-18 **待你编译**：G-UX-BP-LOG。
- 2026-12-18 **编通待手测**：G-UX-BP-PATH。
- 2026-12-18 **编通待手测**：G-UX-BP-COMMON。
- 2026-12-18 **编通待手测**：G-UX-BP-TYPED。
- 2026-12-18 **编通待手测**：G-UX-BP-COND-IO。
- 2026-12-18 **待你编译**：G-UX-BP-CLIP。

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】 | N-27 Soft 下/停/认/删 | 复刻子集 | HW/Mem 层、日志断点面板、分组树 |
| 【NovusDbg】 | N-27 剪贴板多址×无条件行对/址导出 | 复刻子集 | 日志断点面板仍后；ByMulti 导出路径螺旋收口 |

## 待办

### 宿主对齐（可按缺口 · 队首见 [host-align-matrix](../arch/host-align-matrix.md)）

| ID | 域 | 要点 |
|----|----|------|
| G-BP-EXCEPT | BP | 【NovusDbg】异常过滤子集 + 入口/TLS 勾选（接 G-BP-EVENT）。待你编译。仍欠：分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-XCEPT-TABLE | BP | 【NovusDbg】自定义异常码表最多 8 条（加入/删选中；匹配任一即闸停）。待你编译。仍欠：分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-CHANCE | BP | 【NovusDbg】异常一次/二次机会分栏：每项双勾；底栏带（一次）/（二次）。待你编译。持久化见 G-BP-SAVE。仍欠：分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-XCEPT-NOTE | BP | 【NovusDbg】自定义异常码短备注：列表「码 · 备注」；命中底栏带备注。待你编译。持久化见 G-BP-SAVE。仍欠：分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-BP-SAVE | BP | 【NovusDbg】异常过滤+自定义码表写入 QSettings，启动灌回。待你编译。仍欠：分组树。加厚 [fb-bp-suite.md](fb-bp-suite.md) |

### 挂起 · 壳面人话（唤醒：宿主主路径缺口清空后）

| ID | 域 | 要点 |
|----|----|------|
| G-UX-BP-SLIM | BP | 【自有】左栏默认类型 Tab + 列表；细筛勾选进「筛选」；无日志断点不占命中条。筛选勾选/悬停人话，「仅有命中」。待你编译。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-HINT | BP | 【自有】顶栏「断点」主项与左栏行悬停人话，不写账本号。「清次数」。空列表「还没有断点」。归档墙仍后。待你编译。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-COND-HINT | BP | 【自有】条件帮助窗标题/正文去 D57；视图「条件语法帮助」与薄帮助人话；编辑条件标题不写 breakCondition。归档条件螺旋仍后。待你编译。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-LOG | BP | 【自有】常用断点动作底栏人话：复制列表/Soft·HW·Mem/有无条件/址、统计、清条件、粘贴·复制·清选中条件、粘贴 HW/Mem、清空 Soft·HW·Mem 及分类型清条件；去「断点：」前缀与 D★A。归档导出与有条件址复合墙仍后。待你编译。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-PATH | BP | 【自有】断点首路径底栏去「断点：」：下/删 Soft·HW·Mem·日志断、启停、写/清条件、条件为假穿过、清空全部、粘贴 Soft、条件导入/批量。归档导出墙仍后。编通待手测。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-COMMON | BP | 【自有】断点常用复制/粘贴/统计/清条件/分类型清空悬停人话，去 N-27/D★/breakCondition；Soft·HW·Mem 条件统计底栏同。分型 → txt 与有条件址复合墙仍后。编通待手测。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-TYPED | BP | 【自有】Soft/HW/Mem 分型导出与有/无条件址·整行复制悬停人话（含 → txt）；分型有/无条件计数悬停同。条件表达式 / 址\\t 条件墙仍后。编通待手测。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-COND-IO | BP | 【自有】条件表达式 /「地址+条件」进出与带址统计、可解析整行、多址粘贴悬停人话；对应底栏去「断点：」与 D2xx。D250+ 剪贴板删/对剪贴板行墙仍后。编通待手测。加厚 [fb-bp-suite.md](fb-bp-suite.md) |
| G-UX-BP-CLIP | BP | 【自有】按剪贴板地址删/复制/导出/统计 Soft·HW·Mem（含读写执行与有无条件）悬停人话；对应底栏去「断点：」与 D250～311。残缺「剪贴板 0x ∩」与纯账本号 D542+ 墙仍后。待你编译。加厚 [fb-bp-suite.md](fb-bp-suite.md) |

### 挂起（2026-12-16 改口 · 不进当前缺口）

| ID | 要点 | 唤醒 |
|----|------|------|
| R-3751～3758 | 按 hits 排序勾选 | 日志断点手测通过后再开 |
| R-3761～3768 | 简单分组名旁注 | 同上；分组树仍后 |
| R-3771～3778 | HW-W/Mem-R/Mem-X 启停 | 日志断点之后；不与本块混开 |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。
