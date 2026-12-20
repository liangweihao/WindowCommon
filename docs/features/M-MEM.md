# M-MEM · 内存 · 图 · Dump

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

Memory Map/Dump、内存图常驻

## 附件 / FB 文档

- [fb-map-dump.md](fb-map-dump.md)（Map/Dump · 过滤 · 节名 · 改保护）
- [fb-dump-ascii-runs.md](fb-map-dump.md)（宜择机并入 map-dump）

## 交叉引用

- M-CPU（跳转）
- M-MOD（模块区间）
- M-THR（栈槽 / CSP · 已在 THR 面落地）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W4-121 | MEM | buildMemoryMapRows |
| W4-122 | MEM | 常驻列表 |
| W4-123 | MEM | 刷新 |
| W4-124 | MEM | 未调试 |
| W4-125 | MEM | 随刷新 |
| W4-126 | MEM | 空图 |
| W4-127 | MEM | 与Map工作区对齐 |
| W4-128 | MEM | 导出需求 |
| W4-129 | MEM | 过滤需求 |
| W4-130 | MEM | 文档 |
| W4-131 | MEM | buildMemoryMapRows（去重并入） |
| W4-132 | MEM | 常驻列表（去重并入） |
| W4-134 | MEM | 未调试（去重并入） |
| W4-135 | MEM | 随刷新（去重并入） |
| W4-136 | MEM | 空图（去重并入） |
| W4-137 | MEM | 与Map工作区对齐（去重并入） |
| W4-138 | MEM | 导出需求（去重并入） |
| W4-139 | MEM | 过滤需求（去重并入） |
| W4-140 | MEM | 文档（去重并入） |
| R-301 | MEM | Dump（选中/工作台） |
| R-302 | MEM | Map（常驻 + 工作台） |
| R-303 | MEM | 栈槽（交叉 M-THR） |
| R-304 | MEM | 栈导出（视图菜单已有） |
| R-305 | MEM | CSP 跟随（栈 Dump） |
| R-306 | MEM | 读写失败提示（试读不可读明文） |
| R-307 | MEM | 对齐（工作台分栏） |
| R-308 | MEM | 导出 |
| R-309 | MEM | 复制 |
| R-310 | MEM | 刷新 |
| R-531 | DUMP | Dump 提取 ≥4 可打印串 |
| R-532 | DUMP | `; ascii: "…"` 旁注行 |
| R-533 | DUMP | 工作台勾选开关 |
| R-534 | DUMP | 附加态 Dump 同步 |
| R-535 | DUMP | 导出/复制含旁注 |
| R-536 | DUMP | 无串诚实（仅 hex） |
| R-537 | DUMP | 性能帽（每窗串上限） |
| R-538 | DUMP | 文档 |
| R-541 | MAP | 勾选「可执行」过滤 |
| R-542 | MAP | 勾选「可写」过滤 |
| R-543 | MAP | 勾选「只读」过滤 |
| R-544 | MAP | 与子串过滤叠加 |
| R-545 | MAP | 全不勾=全显 |
| R-546 | MAP | 无命中诚实文案 |
| R-547 | MAP | 着色不回归 |
| R-548 | MAP | 文档对照 [fb-map-dump.md](fb-map-dump.md) |
| R-621 | MAP | 内存图行附节名列（有则显示） |
| R-622 | MAP | 无节名诚实空/「—」 |
| R-623 | MAP | 节名参与子串过滤 |
| R-624 | MAP | 与保护勾选叠加 |
| R-625 | MAP | 复制/导出行含节名 |
| R-626 | MAP | 刷新后节名不丢 |
| R-627 | MAP | 附加/调试态均可（有模块映射时） |
| R-628 | MAP | 文档对照 [fb-map-dump.md](fb-map-dump.md) |
| R-661 | MAP | 选中映射行可改保护 |
| R-662 | MAP | 常用档：R / RW / RX / RWX（及本已有枚举对齐） |
| R-663 | MAP | VirtualProtectEx；失败 ACCESS_DENIED 明文 |
| R-664 | MAP | 闸停可写才可操作 |
| R-665 | MAP | 底栏结论：成功/失败 |
| R-666 | MAP | 改后刷新图与保护列；过滤仍有效 |
| R-667 | MAP | 无选中诚实提示 |
| R-668 | MAP | 文档对照 [fb-map-dump.md](fb-map-dump.md) |
| R-741 | DUMP | 工作台「写选中/写字节」闸停可用不回归；加「跟 CSP」旁钮若缺 |
| R-742 | DUMP | 跟 CIP / 跟 CSP 一键跳工作台 |
| R-743 | DUMP | 未调试诚实拒 |
| R-744 | DUMP | 跳转后刷新 hex |
| R-745 | DUMP | 与常驻图 Dump选中不打架 |
| R-746 | DUMP | 本刀不做多类型 Dump 窗 |
| R-747 | DUMP | 本刀不做跟随多寄存器多窗 |
| R-748 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 Map/Dump 常驻 + 保护过滤/节名/改保护 + ASCII 旁注；统一见 [fb-map-dump.md](fb-map-dump.md)（ASCII 细节暂 [fb-dump-ascii-runs.md](fb-map-dump.md)，宜并入）。
- 2026-12-15 **编通待手测**：Dump 跟 CIP/CSP R-741～748。

### 已交付 · 本批加厚（编通待手测）

| ID | 域 | 要点 |
|----|----|------|
| R-841 | DUMP | Dump 工作台 UTF-16 串旁注勾选（对偶 ASCII） |
| R-842 | DUMP | `; u16: "…"` 旁注行 |
| R-843 | DUMP | 默认关或与 ASCII 可叠须标明 |
| R-844 | DUMP | 跳转/刷新后旁注同步 |
| R-845 | DUMP | 复制 Dump 含旁注 |
| R-846 | DUMP | 无串诚实（仅 hex） |
| R-847 | DUMP | 本刀不做多类型 Dump 窗 |
| R-848 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md)（禁新微文） |

- 2026-12-15 **编通待手测**：Dump UTF-16 旁注 R-841～848。

| ID | 域 | 要点 |
|----|----|------|
| R-911 | DUMP | 工作台「RAX」旁钮（对偶 CIP/CSP） |
| R-912 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-913 | DUMP | 跳转后刷 hex |
| R-914 | DUMP | 与 CIP/CSP 不打架 |
| R-915 | DUMP | x86 用 EAX 同钮文案或 tooltip 标明 |
| R-916 | DUMP | ASCII/U16 旁注不回归 |
| R-917 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-918 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump 跟 RAX R-911～918。

| ID | 域 | 要点 |
|----|----|------|
| R-971 | DUMP | 工作台「RBX」旁钮（对偶 RAX；x86=EBX） |
| R-972 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-973 | DUMP | 跳转后刷 hex |
| R-974 | DUMP | 与 CIP/CSP/RAX 不打架 |
| R-975 | DUMP | tooltip 标明 x86=EBX |
| R-976 | DUMP | ASCII/U16 旁注不回归 |
| R-977 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-978 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump 跟 RBX R-971～978。

| ID | 域 | 要点 |
|----|----|------|
| R-1051 | DUMP | 工作台「RCX」旁钮（对偶 RBX；x86=ECX） |
| R-1052 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1053 | DUMP | 跳转后刷 hex |
| R-1054 | DUMP | 与 CIP/CSP/RAX/RBX 不打架 |
| R-1055 | DUMP | tooltip 标明 x86=ECX |
| R-1056 | DUMP | ASCII/U16 旁注不回归 |
| R-1057 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1058 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1081 | MAP | 内存图导出记住上次路径（QSettings） |
| R-1082 | MAP | 空路径回落默认文件名 |
| R-1083 | MAP | 失败不写坏路径 |
| R-1084 | MAP | 导出跟可见过滤行 |
| R-1085 | MAP | 与 Dump 工作台不打架 |
| R-1086 | MAP | 复制不回归 |
| R-1087 | MAP | 本刀不做完整 Map GUI |
| R-1088 | MAP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump 跟 RCX R-1051～1058 · 内存图导出路径 R-1081～1088。

| ID | 域 | 要点 |
|----|----|------|
| R-1131 | DUMP | 工作台「RDX」旁钮（对偶 RCX；x86=EDX） |
| R-1132 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1133 | DUMP | 跳转后刷 hex |
| R-1134 | DUMP | 与 CIP/CSP/RAX/RBX/RCX 不打架 |
| R-1135 | DUMP | tooltip 标明 x86=EDX |
| R-1136 | DUMP | ASCII/U16 旁注不回归 |
| R-1137 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1138 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump 跟 RDX R-1131～1138。

| ID | 域 | 要点 |
|----|----|------|
| R-1211 | DUMP | 工作台「RSI」旁钮（x86=ESI） |
| R-1212 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1213 | DUMP | 跳转后刷 hex |
| R-1214 | DUMP | 与既有寄存器钮不打架 |
| R-1215 | DUMP | tooltip 标明 x86=ESI |
| R-1216 | DUMP | ASCII/U16 旁注不回归 |
| R-1217 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1218 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1221 | DUMP | 工作台「RDI」旁钮（x86=EDI） |
| R-1222 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1223 | DUMP | 跳转后刷 hex |
| R-1224 | DUMP | 与 RSI 等不打架 |
| R-1225 | DUMP | tooltip 标明 x86=EDI |
| R-1226 | DUMP | ASCII/U16 旁注不回归 |
| R-1227 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1228 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1251 | DUMP | CIP Dump 导出记住上次路径（`cipDumpExport`） |
| R-1252 | DUMP | 空路径回落默认文件名 |
| R-1253 | DUMP | 失败不写坏路径 |
| R-1254 | DUMP | 未调试诚实拒 |
| R-1255 | DUMP | 与工作台导出不打架 |
| R-1256 | DUMP | 复制 Dump 不回归 |
| R-1257 | DUMP | 本刀不做多类型 Dump 窗 |
| R-1258 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump RSI/RDI R-1211～1228 · CIP Dump 导出路径 R-1251～1258。

| ID | 域 | 要点 |
|----|----|------|
| R-1291 | DUMP | 工作台「RBP」旁钮（x86=EBP） |
| R-1292 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1293 | DUMP | 跳转后刷 hex |
| R-1294 | DUMP | 与 RSI/RDI 等不打架 |
| R-1295 | DUMP | tooltip 标明 x86=EBP |
| R-1296 | DUMP | ASCII/U16 旁注不回归 |
| R-1297 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1298 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1301 | DUMP | 工作台「R8」旁钮（仅 x64；x86 诚实拒） |
| R-1302 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1303 | DUMP | 跳转后刷 hex |
| R-1304 | DUMP | 与 RBP 等不打架 |
| R-1305 | DUMP | tooltip 标明仅 x64 |
| R-1306 | DUMP | ASCII/U16 旁注不回归 |
| R-1307 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1308 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1321 | MAP | 菜单「导出 Memory map」接 `memMapExport`（与常驻面板同键） |
| R-1322 | MAP | 空路径回落默认文件名 |
| R-1323 | MAP | 失败不写坏路径 |
| R-1324 | MAP | 未附加/调试诚实拒 |
| R-1325 | MAP | 与常驻面板导出不打架 |
| R-1326 | MAP | 复制不回归 |
| R-1327 | MAP | 本刀不做完整 Map GUI |
| R-1328 | MAP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump RBP/R8 R-1291～1308 · 菜单 MemMap 导出路径 R-1321～1328。

| ID | 域 | 要点 |
|----|----|------|
| R-1371 | DUMP | 工作台「R9」旁钮（仅 x64；x86 诚实拒） |
| R-1372 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1373 | DUMP | 跳转后刷 hex |
| R-1374 | DUMP | 与 R8/R10 不打架 |
| R-1375 | DUMP | tooltip 标明仅 x64 |
| R-1376 | DUMP | ASCII/U16 旁注不回归 |
| R-1377 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1378 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1381 | DUMP | 工作台「R10」旁钮（仅 x64；x86 诚实拒） |
| R-1382 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1383 | DUMP | 跳转后刷 hex |
| R-1384 | DUMP | 与 R9 等不打架 |
| R-1385 | DUMP | tooltip 标明仅 x64 |
| R-1386 | DUMP | ASCII/U16 旁注不回归 |
| R-1387 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1388 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1441 | MEM | 工具「保存内存」记住上次路径（`saveMem`） |
| R-1442 | MEM | 空路径回落默认文件名 |
| R-1443 | MEM | 失败不写坏路径 |
| R-1444 | MEM | 「加载内存」同键起步 |
| R-1445 | MEM | 与 MapDump 导出不打架 |
| R-1446 | MEM | CIP Dump 导出不回归 |
| R-1447 | MEM | 本刀不做多区段批存 |
| R-1448 | MEM | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump R9/R10 R-1371～1388 · 保存内存记路径 R-1441～1448。

| ID | 域 | 要点 |
|----|----|------|
| R-1451 | DUMP | 工作台「R11」旁钮（仅 x64；x86 诚实拒） |
| R-1452 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1453 | DUMP | 跳转后刷 hex |
| R-1454 | DUMP | 与 R10/R12 不打架 |
| R-1455 | DUMP | tooltip 标明仅 x64 |
| R-1456 | DUMP | ASCII/U16 旁注不回归 |
| R-1457 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1458 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1461 | DUMP | 工作台「R12」旁钮（仅 x64；x86 诚实拒） |
| R-1462 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1463 | DUMP | 跳转后刷 hex |
| R-1464 | DUMP | 与 R11/R13 不打架 |
| R-1465 | DUMP | tooltip 标明仅 x64 |
| R-1466 | DUMP | ASCII/U16 旁注不回归 |
| R-1467 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1468 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1521 | DUMP | 工作台「R13」旁钮（仅 x64；x86 诚实拒） |
| R-1522 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1523 | DUMP | 跳转后刷 hex |
| R-1524 | DUMP | 与 R12 等不打架 |
| R-1525 | DUMP | tooltip 标明仅 x64 |
| R-1526 | DUMP | ASCII/U16 旁注不回归 |
| R-1527 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1528 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump R11/R12/R13 R-1451～1468 · R-1521～1528。

| ID | 域 | 要点 |
|----|----|------|
| R-1531 | DUMP | 工作台「R14」旁钮（仅 x64；x86 诚实拒） |
| R-1532 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1533 | DUMP | 跳转后刷 hex |
| R-1534 | DUMP | 与 R13/R15 不打架 |
| R-1535 | DUMP | tooltip 标明仅 x64 |
| R-1536 | DUMP | ASCII/U16 旁注不回归 |
| R-1537 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1538 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |
| R-1541 | DUMP | 工作台「R15」旁钮（仅 x64；x86 诚实拒） |
| R-1542 | DUMP | 未调试/寄存器=0 诚实拒 |
| R-1543 | DUMP | 跳转后刷 hex |
| R-1544 | DUMP | 与 R14 等不打架 |
| R-1545 | DUMP | tooltip 标明仅 x64 |
| R-1546 | DUMP | ASCII/U16 旁注不回归 |
| R-1547 | DUMP | 本刀不做多寄存器多窗跟随 |
| R-1548 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-15 **编通待手测**：Dump R14/R15 R-1531～1548。
- 2026-12-16 **编通待手测**：G-MEM-LINE。
- 2026-12-16 **编通待手测**：G-MEM-INSN。
- 2026-12-16 **编通待手测**：G-MEM-ROW。
- 2026-12-16 **编通待手测**：G-MEM-ARROW。
- 2026-12-16 **编通待手测**：G-MEM-DBL。
- 2026-12-16 **编通待手测**：G-MEM-VAL。
- 2026-12-17 **待你编译**：G-MEM-PTR。
- 2026-12-17 **待你编译**：G-MEM-END。
- 2026-12-17 **待你编译**：G-MEM-PAGE。
- 2026-12-17 **待你编译**：G-MEM-BASE。
- 2026-12-17 **待你编译**：G-MEM-PROT。
- 2026-12-17 **待你编译**：G-MEM-SIZE。
- 2026-12-17 **手测 OK**：G-T2-DUMP（随 G-T2-WALK）。
- 2026-12-17 **手测 OK**：G-T2-DISASM（随 G-T2-WALK）。
- 2026-12-17 **手测 OK**：G-T2-WALK（用户「测试通过」· 层包见 M-CPU）。

| ID | 域 | 要点 |
|----|----|------|
| G-MEM-LINE | DUMP | 【NovusDbg】反汇选中行 Dump：点「Dump 这一行」，同一个工作台跟到该地址。没有地址就拒绝。未调试灰。双击反汇、寄存器旁钮不改。编通待手测。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-INSN | DUMP | 【NovusDbg】同一 Dump 工作台可按指令看：勾上后这块改成反汇，关掉回到字节。未调试写明不能按指令看。反汇主视图、CIP 到 R15 旁钮不改。编通待手测。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-ROW | DUMP | 【NovusDbg】Dump 跟这一行：光标放在有地址的字节行或指令行，点「跟这一行」，同一块跟到该址。没有地址就拒绝。按指令看、旁钮、左侧反汇不改。编通待手测。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-ARROW | DUMP | 【NovusDbg】Dump 跟箭头：光标所在行有 → 0x 时，同一块跟到那个目标。没有直接目标就拒绝。跟这一行仍跟本行地址。左侧反汇不改。编通待手测。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-DBL | DUMP | 【NovusDbg】双击 Dump 行：有 → 0x 就跟箭头，否则跟本行地址。两样都没有就拒绝，地址不动。跟这一行、跟箭头按钮不改。左侧反汇不改。编通待手测。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-VAL | DUMP | 【NovusDbg】跟这个值：光标放在 RIP/RSP/RAX～R15 行，点「跟这个值」，同一个 Dump 工作台打开该值。不是这种行就拒绝。值为 0 时工作台仍拒。跟这段、工作台里的 CIP～R15 旁钮、反汇不改。编通待手测。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-PTR | DUMP | 【NovusDbg】跟指针：Dump 字节行上点「跟指针」，同一块打开这一行开头的小端指针。32 位进程按 4 字节，其余按 8。按指令看、注释行、dd/f32 行、凑不齐、或指针为 0，就拒绝且地址不动。跟这一行、跟箭头、双击不改。待你编译。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-END | MAP | 【NovusDbg】跟区尾：内存图选中一条区划，点「跟区尾」，同一个 Dump 工作台打开基址加大小的开区间结尾。没选中写「请先选中区划」。没有大小写「这一区没有结尾」。Dump选中和双击仍跟基址。待你编译。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-PAGE | DUMP | 【NovusDbg】上一页 / 下一页：Dump 工作台里同一块往回或往下 256 字节。还没有基址写「这一块还没有地址」。基址小于 256 写「前面没有这一页」。跟这一行、跟指针不改。待你编译。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-BASE | MAP | 【NovusDbg】复制基址：选中一条内存区划，点「复制基址」，剪贴板只有这一区的基址。没选中写「请先选中区划」。复制仍是整张图。跟区尾、Dump选中不改。待你编译。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-PROT | MAP | 【NovusDbg】复制保护：选中一条内存区划，点「复制保护」，剪贴板只有保护标记，例如 R-X 或 RWX。没选中或是表头，写「请先选中区划」。认不出保护，写「这一区没有保护」。复制基址仍复制基址。改保护不改。待你编译。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-SIZE | MAP | 【NovusDbg】复制大小：选中一条内存区划，点「复制大小」，剪贴板只有这一区的大小。没选中或是表头，写「请先选中区划」。没有大小写「这一区没有大小」。复制基址仍复制基址。复制保护仍复制保护。跟区尾仍打开 Dump。改保护不改。待你编译。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-T2-DUMP | T2 | 【NovusDbg】Dump 开着时主窗口还能步过、步入、继续。每次停住，这块显示当前指令的字节。没有 CIP 写「没有 CIP」。关掉 Dump 之后步过仍可用。未调试仍写「请先附加/调试」。写字节、回滚、工作台里的 CIP 旁钮不改。不新开第二个 Dump 窗。手测 OK（随 G-T2-WALK · 2026-12-17）。仍欠：完整浏览器、多类型 Dump 窗、跟随寄存器多窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-T2-DISASM | T2 | 【NovusDbg】Dump 里写字节成功后，反汇按当前指令重解，画面跟内存一致。底栏仍只写「已写入，可以回滚」（或没有原字节时的「已写入」），不另叠一句。没有 CIP 或解不出时反汇不动，Dump 仍显示新字节。汇编、NOP、回滚选中原来就会刷反汇，不改。不新开 Dump 窗。手测 OK（随 G-T2-WALK · 2026-12-17）。仍欠：完整浏览器、多类型 Dump 窗。加厚 [fb-map-dump.md](fb-map-dump.md) |
| G-MEM-WIN | MEM | 【NovusDbg】内存图与 Dump 里点「再开一块」，得到标题为「Dump 第二块」的窗口。两块地址分开：第一块翻页、写字节不改第二块。再点一次只把第二块拿到前面，不改它的地址。关掉第二块，第一块还在。未调试写「请先进入调试」。只有这两块。手测 OK（2026-12-18）。加厚 [fb-map-dump.md](fb-map-dump.md) |

- 2026-12-18 **待你编译**：G-UX-DUMP-HINT。
- 2026-12-18 **手测 OK**：G-MEM-WIN。

## 待办

### 宿主对齐（可按缺口）

（本模块无开放宿主缺口；队首见 [host-align-matrix](../arch/host-align-matrix.md)。）

### 挂起 · 壳面人话（唤醒：宿主主路径缺口清空后）

| ID | 域 | 要点 |
|----|----|------|
| G-UX-DUMP-HINT | MEM | 【自有】内存图常驻与 Dump 工作台悬停人话，不写账本号。空列表「停住后列出」。保护勾选 / 复制 / 导出 / Dump选中 / 跟区尾 / 改保护；工作台 CIP～R15、旁注、按指令看、写字节、跟行/箭头/指针、翻页。Graph 窗标题去掉 L1。待你编译。加厚 [fb-map-dump.md](fb-map-dump.md) |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。

```mermaid
flowchart LR
  A[刷新内存图] --> B[过滤]
  B --> C[双击/Dump选中]
  C --> D[MapDump工作台]
  B --> E[复制/导出]
```
