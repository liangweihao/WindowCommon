# M-CPU · 反汇编与导航

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

FB-CPU、指令旁注、CIP/跳转、栈槽跟跳入口

## 附件 / FB 文档

- [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md)
- [fb-cip-highlight.md](fb-cpu-virtual-disasm.md)（CIP ▶ + 跟跳箭头）
- [fb-rflags-annotate.md](fb-cpu-virtual-disasm.md)（FLAGS 旁注 + 改写）
- [fb-seg-regs-annotate.md](fb-cpu-virtual-disasm.md)
- [fb-regs-change-highlight.md](fb-cpu-virtual-disasm.md)
- [fb-cpu-assemble-writeback.md](fb-cpu-virtual-disasm.md)
- [fb-patch-log.md](fb-patch-rollback.md)
- [fb-patch-rollback.md](fb-patch-rollback.md)
- [fb-xref-thicken.md](fb-xref.md)
- [fb-insn-help.md](fb-cpu-virtual-disasm.md)

## 交叉引用

- M-SYM（符号旁注/PDB）
- M-THR（调用栈双击）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W4-182 | ASM | 模块旁注 |
| W2-062 | ASM | call目标旁注 |
| W2-063 | ASM | jmp目标旁注 |
| W2-064 | ASM | 跳过分号行 |
| W2-065 | ASM | 去重旁注 |
| W2-066 | ASM | 中文注释分隔 |
| W2-067 | ASM | 跟 disasmWindow |
| W2-068 | ASM | 跟 applyDisasm |
| W2-059 | ASM | 性能上限 |
| W2-060 | ASM | 对齐 CIP |
| W3-161 | ASM | SymFromAddr |
| W3-163 | ASM | 符号旁注 |
| W3-164 | ASM | call目标 |
| W3-165 | ASM | jmp目标 |
| W3-166 | ASM | 去重 |
| W3-167 | ASM | 分号跳过 |
| W4-178 | ASM | ensureSym |
| W4-174 | ASM | 性能 |
| W3-170 | ASM | 对齐disasmWindow |
| W4-181 | ASM | Sym旁注 |
| W4-173 | ASM | 回归 |
| W4-175 | ASM | 分号 |
| W4-176 | ASM | call |
| W4-177 | ASM | jmp |
| W4-179 | ASM | PDB路径 |
| W4-180 | ASM | 文档 |
| W2-079 | ASM | 性能上限（加厚：每窗≤96行旁注 / ≤48次 Sym） |
| W2-080 | ASM | 对齐 CIP（加厚：preferCip 优先旁注） |
| W4-192 | ASM | 模块旁注（去重并入） |
| W2-072 | ASM | call目标旁注（加厚：目标模块+符号） |
| W2-073 | ASM | jmp目标旁注（含 jcc） |
| W2-074 | ASM | 跳过分号行（去重并入） |
| W2-075 | ASM | 去重旁注（已有 `  ; ` 则跳过） |
| W2-076 | ASM | 中文注释分隔（`  ; `） |
| W2-077 | ASM | 跟 disasmWindow（buildDisasm 也走旁注） |
| W2-078 | ASM | 跟 applyDisasm（停住快照旁注） |
| W3-171 | ASM | SymFromAddr（去重并入） |
| W3-173 | ASM | 符号旁注（去重并入） |
| W3-174 | ASM | call目标（去重并入） |
| W3-175 | ASM | jmp目标（去重并入） |
| W3-176 | ASM | 去重（去重并入） |
| W3-177 | ASM | 分号跳过（去重并入） |
| W4-198 | ASM | ensureSym（去重并入） |
| W4-194 | ASM | 性能（去重并入） |
| W3-180 | ASM | 对齐disasmWindow（去重并入） |
| W4-193 | ASM | 回归（去重并入） |
| W4-195 | ASM | 分号（去重并入） |
| W4-196 | ASM | call（去重并入） |
| W4-197 | ASM | jmp（去重并入） |
| W4-199 | ASM | PDB路径（去重并入） |
| W4-200 | ASM | 文档（去重并入） |
| W4-191 | ASM | Sym旁注（去重并入） |
| R-351 | ASM | 入口：反汇当前行 / 视图菜单 / 右键「汇编…」/ 工具 assemble |
| R-352 | ASM | 输入助记符或 hex（迷你表 + hex） |
| R-353 | ASM | 预览编码字节（写前 QMessageBox） |
| R-354 | ASM | 写回目标进程（闸停 `bpUiEnabled`） |
| R-355 | ASM | 短填 NOP / 超长拒（`prepareAssemblePatch` + 行槽） |
| R-356 | ASM | 失败明文（编码/权限/不可写页） |
| R-357 | ASM | 写后 `viewDisasmAt` 刷新 |
| R-358 | ASM | 底栏「结论：」一行 |
| R-371 | PATCH | 常驻补丁日志面板 |
| R-372 | PATCH | 行来自 `sessionPatchLogRows` |
| R-373 | PATCH | 双击解析 0x 跟跳 |
| R-374 | PATCH | 刷新（含汇编写回后同刷） |
| R-375 | PATCH | 子串过滤 |
| R-376 | PATCH | 复制面板 |
| R-377 | PATCH | 导出 txt |
| R-378 | PATCH | 空/未调试/断开占位 |
| R-441 | HELP | 当前反汇行解析助记符 |
| R-442 | HELP | 迷你助记符释义表 |
| R-443 | HELP | 反汇旁常驻帮助条 |
| R-444 | HELP | 选行变化刷新帮助 |
| R-445 | HELP | 视图菜单「助记符帮助（当前行）」 |
| R-446 | HELP | 寄存器帮助（RAX/RCX…） |
| R-447 | HELP | 视图菜单「寄存器帮助」 |
| R-448 | HELP | 未知助记符诚实「未收录」 |
| R-421 | XREF | 入边列表子串过滤 |
| R-422 | XREF | 出边列表子串过滤 |
| R-423 | XREF | 复制入边 |
| R-424 | XREF | 复制出边 |
| R-425 | XREF | 导出入边 txt |
| R-426 | XREF | 导出出边 txt |
| R-427 | XREF | 过滤无命中诚实空 |
| R-428 | XREF | 找引用后过滤源保留（重扫重置） |
| R-481 | CIP | CIP 行前缀 `▶` |
| R-482 | CIP | 绿底高亮保留/加强 |
| R-483 | CIP | CIP 横幅标签（址·行号） |
| R-484 | CIP | 「滚到 CIP 高亮」就地滚动 |
| R-485 | CIP | 窗内无 CIP → 回真 CIP |
| R-486 | CIP | 视图菜单入口 |
| R-487 | CIP | 解析行址兼容 `▶` 前缀 |
| R-488 | CIP | 文档 |
| R-491 | FLAGS | 寄存器面板输出 RFLAGS/EFLAGS 值 |
| R-492 | FLAGS | 位旁注 CF/PF/AF/ZF/SF/TF/IF/DF/OF |
| R-493 | FLAGS | buildRegs 接入 |
| R-494 | FLAGS | formatRegsFromContext 接入 |
| R-495 | FLAGS | 视图线程 GetThreadContext 同显 |
| R-496 | FLAGS | 复制/导出含 FLAGS |
| R-497 | FLAGS | 未调试诚实 |
| R-498 | FLAGS | 文档 |
| R-501 | PATCH | 写回前读原字节 |
| R-502 | PATCH | 日志行带 was: hex |
| R-503 | PATCH | 「回滚选中」按钮 |
| R-504 | PATCH | 回滚写回原字节 |
| R-505 | PATCH | 已回滚标记不可再滚 |
| R-506 | PATCH | 无原字节诚实失败 |
| R-507 | PATCH | 闸停可写才回滚 |
| R-508 | PATCH | 文档 |
| R-571 | REG | 停住时对比上次寄存器文本 |
| R-572 | REG | 变化行黄底 ExtraSelection |
| R-573 | REG | 按 `名=` 键对齐比较 |
| R-574 | REG | 首次停住不高亮（无基线） |
| R-575 | REG | 断开清空基线与高亮 |
| R-576 | REG | 跟跳/切线程同刷仍比变化 |
| R-577 | REG | 复制/导出仍纯文本 |
| R-578 | REG | 文档 |
| R-611 | REG | 寄存器面板输出 CS/DS/ES/FS/GS/SS |
| R-612 | REG | 段值十六进制旁注（选择子） |
| R-613 | REG | `buildRegs` / `formatRegsFromContext` 接入 |
| R-614 | REG | 视图线程 GetThreadContext 同显 |
| R-615 | REG | 复制/导出含段寄存器行 |
| R-616 | REG | x86/x64 字段名诚实（缺则跳过） |
| R-617 | REG | 未调试诚实占位 |
| R-618 | REG | 文档对照 [fb-seg-regs-annotate.md](fb-cpu-virtual-disasm.md) |
| R-651 | REG | FLAGS 旁注行可切换常用位（CF/PF/AF/ZF/SF/DF/OF） |
| R-652 | REG | 切换后写回调试上下文 |
| R-653 | REG | 闸停可写才可操作 |
| R-654 | REG | 写失败明文 |
| R-655 | REG | 写后刷新旁注；可叠变化黄底 |
| R-656 | REG | 复制/导出含新 FLAGS |
| R-657 | REG | 本刀不改段选择子 |
| R-658 | REG | 文档对照 [fb-rflags-annotate.md](fb-cpu-virtual-disasm.md) |
| R-671 | CPU | 反汇窗 call/jmp 行侧栏跟跳箭头 |
| R-672 | CPU | 跟跳到窗内/可解目标 |
| R-673 | CPU | 薄回跳栈（压栈） |
| R-674 | CPU | 「返回」弹栈回上一址 |
| R-675 | CPU | 无目标/窗外诚实提示 |
| R-676 | CPU | 与 CIP ▶ / 最近跟跳不打架 |
| R-677 | CPU | 本刀不做完整跟跳栈 GUI |
| R-678 | CPU | 文档对照 [fb-cip-highlight.md](fb-cpu-virtual-disasm.md) |
| R-691 | REG | 段寄存器行可改选择子（CS/DS/ES/FS/GS/SS） |
| R-692 | REG | 闸停写回上下文（SetContextDataEx 段寄存器） |
| R-693 | REG | 输入十六进制选择子；非法拒写明文 |
| R-694 | REG | 写后刷新段行；可叠变化黄底 |
| R-695 | REG | 复制/导出含新值 |
| R-696 | REG | 未闸停拒写 |
| R-697 | REG | 本刀不做完整段描述符解码 |
| R-698 | REG | 文档对照 [fb-seg-regs-annotate.md](fb-cpu-virtual-disasm.md) |
| R-731 | CPU | 跟跳历史迷你列表（`disasmNavHistory_` 常驻可见） |
| R-732 | CPU | 双击历史项跟跳；与 ←→ 同步 |
| R-733 | CPU | 真停住清历史时列表同步空 |
| R-734 | CPU | 当前索引高亮 |
| R-735 | CPU | 与「最近跟跳」面板不打架（可并列） |
| R-736 | CPU | 空历史诚实占位 |
| R-737 | CPU | 本刀不做完整跟跳栈 GUI |
| R-738 | CPU | 加厚 [fb-cip-highlight.md](fb-cpu-virtual-disasm.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 本批：`annotateDisasmLines(preferCip)` 性能帽 + CIP 优先 + call/jmp/jcc 目标符号；`buildDisasm` 接入旁注。见 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-03 子集：`prepareAssemblePatch` + 预览确认写回 + 行槽 NOP 填；见 [fb-cpu-assemble-writeback.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-18 子集：会话补丁日志常驻；见 [fb-patch-log.md](fb-patch-rollback.md)。
- 2026-12-15 xref 过滤/复制/导出加厚；见 [fb-xref-thicken.md](fb-xref.md)。
- 2026-12-20 找引用/分析模块改工人异步 + loading（`xrefBusy_` / `isXrefJobBusy`）；见 [fb-xref.md](fb-xref.md)。
- 2026-12-15 N-32 迷你助记符/寄存器帮助；见 [fb-insn-help.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-29 CIP `▶` 高亮+横幅+滚到；见 [fb-cip-highlight.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-12 FLAGS 旁注+改写；见 [fb-rflags-annotate.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-18 补丁回滚选中；见 [fb-patch-rollback.md](fb-patch-rollback.md)。
- 2026-12-15 N-12 寄存器变化黄底；见 [fb-regs-change-highlight.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-12 段寄存器旁注+改选择子；见 [fb-seg-regs-annotate.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 N-29 CIP 高亮+跟跳箭头；见 [fb-cip-highlight.md](fb-cpu-virtual-disasm.md)。
- 2026-12-15 **编通待手测**：跟跳历史迷你列表 R-731～738。

### 已交付 · 本批加厚（编通待手测）

| ID | 域 | 要点 |
|----|----|------|
| R-861 | CPU | 反汇常驻「转到地址…」输入（0x…） |
| R-862 | CPU | Enter/按钮跳转；非法拒 |
| R-863 | CPU | 跳转压跟跳历史 |
| R-864 | CPU | 未调试诚实拒 |
| R-865 | CPU | 与 ←→ / 历史列表同步 |
| R-866 | CPU | 与「反汇跳转…」菜单不打架 |
| R-867 | CPU | 本刀不做完整跟跳栈 GUI |
| R-868 | CPU | 加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |

- 2026-12-15 **编通待手测**：转到地址栏 R-861～868。

| ID | 域 | 要点 |
|----|----|------|
| R-961 | PATCH | 补丁日志导出记住上次路径（QSettings） |
| R-962 | PATCH | 空路径回落默认文件名 |
| R-963 | PATCH | 失败不写坏路径 |
| R-964 | PATCH | 导出跟可见过滤行 |
| R-965 | PATCH | 与回滚选中不打架 |
| R-966 | PATCH | 复制不回归 |
| R-967 | PATCH | 本刀不做多文件补丁库 |
| R-968 | PATCH | 加厚 [fb-patch-log.md](fb-patch-rollback.md) |

- 2026-12-15 **编通待手测**：补丁导出记路径 R-961～968。

| ID | 域 | 要点 |
|----|----|------|
| R-1011 | CPU | 反汇「复制选中」→ 仅多选行 |
| R-1012 | CPU | 无选中诚实拒 |
| R-1013 | CPU | 列表支持 ExtendedSelection |
| R-1014 | CPU | 与「复制反汇」全表不打架 |
| R-1015 | CPU | Soft 双击下断不回归 |
| R-1016 | CPU | 跟跳/转到地址不回归 |
| R-1017 | CPU | 本刀不做完整跟跳栈 GUI |
| R-1018 | CPU | 加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |

- 2026-12-15 **编通待手测**：反汇复制选中 R-1011～1018。

| ID | 域 | 要点 |
|----|----|------|
| R-1091 | CPU | 「清空历史」清空跟跳迷你列表 |
| R-1092 | CPU | ←→ 同步灰 |
| R-1093 | CPU | 已空再点无害 |
| R-1094 | CPU | 与真停住清栈不打架 |
| R-1095 | CPU | 双击历史/跟跳目标不回归 |
| R-1096 | CPU | 转到地址不回归 |
| R-1097 | CPU | 本刀不做完整跟跳栈 GUI |
| R-1098 | CPU | 加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |

- 2026-12-15 **编通待手测**：跟跳历史清空 R-1091～1098。

| ID | 域 | 要点 |
|----|----|------|
| R-1241 | REGS | 寄存器导出记住上次路径（`regsExport`） |
| R-1242 | REGS | 空路径回落默认文件名 |
| R-1243 | REGS | 失败不写坏路径 |
| R-1244 | REGS | 与变化黄底/旁注不打架 |
| R-1245 | REGS | 复制寄存器不回归 |
| R-1246 | REGS | 改 FLAGS 不回归 |
| R-1247 | REGS | 本刀不做完整段描述符 |
| R-1248 | REGS | 加厚 [fb-regs-change-highlight.md](fb-cpu-virtual-disasm.md) |
| R-1271 | GRAPH | Graph 导出记住上次路径（`graphExport`） |
| R-1272 | GRAPH | 空路径回落默认文件名 |
| R-1273 | GRAPH | 失败不写坏路径 |
| R-1274 | GRAPH | 未调试诚实拒 |
| R-1275 | GRAPH | 与 Graph 跟跳不打架 |
| R-1276 | GRAPH | 复制 Graph 不回归 |
| R-1277 | GRAPH | 本刀不做块表对齐导出 |
| R-1278 | GRAPH | 加厚 [fb-graph.md](fb-graph.md) |

- 2026-12-15 **编通待手测**：寄存器导出路径 R-1241～1248 · Graph 导出路径 R-1271～1278。

| ID | 域 | 要点 |
|----|----|------|
| R-1501 | PATCH | 工具「导出补丁日志」接 `patchExport`（与面板同键） |
| R-1502 | PATCH | 空路径回落默认文件名 |
| R-1503 | PATCH | 失败不写坏路径 |
| R-1504 | PATCH | 与面板导出不打架 |
| R-1505 | PATCH | 回滚选中不回归 |
| R-1506 | PATCH | 迷你写回不回归 |
| R-1507 | PATCH | 本刀不做多文件补丁库 |
| R-1508 | PATCH | 加厚 [fb-patch-log.md](fb-patch-rollback.md) |
| G-CPU-NAV | CPU | 【NovusDbg】跟跳历史复制全部 + 导出记路径。编通待统一手测。仍欠完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-REG | CPU | 【NovusDbg】闸停写 RAX～R15 十六进制，非法拒，写后黄底。编通待统一手测。仍欠完整段描述符。加厚 [fb-regs-change-highlight.md](fb-cpu-virtual-disasm.md) |
| G-CPU-SEG | CPU | 【NovusDbg】闸停看段描述符：CS/DS/ES/FS/GS/SS 各一行，带 base、limit、类型名、DPL。读不到只标该行不可读。编通待手测。仍欠 GDT 浏览器、改访问权。加厚 [fb-seg-regs-annotate.md](fb-cpu-virtual-disasm.md) |
| G-CPU-INSN | CPU | 【NovusDbg】跟跳历史每一行带当时那一窗的首条指令；解不出写「无指令」。复制和导出带上这句。编通待手测。仍欠完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-FROM | CPU | 【NovusDbg】跟跳记下离开的那一条。选中该历史点「跟来处」回到那一条；没有来处则底栏拒绝。← → 与双击仍按窗。未闸停灰。编通待手测。仍欠完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-RUN | CPU | 【NovusDbg】跑到选中行：闸停时选中不是当前 CIP 的反汇，点「跑到这里」，下次停在那一条。没有地址或已在这一行就拒绝。已有断点沿用、不删。临时断点下次停住卸掉，不进列表。未闸停灰。编通待手测。仍欠完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-OUT | CPU | 【NovusDbg】步出：闸停时点「步出」，停在当前帧返回后的那一条。走不出返回地址就拒绝。已有断点沿用、不删。临时断点不进列表，下次停住卸掉。未闸停灰。编通待手测。仍欠完整跟跳栈 GUI、完整调用栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DBL | CPU | 【NovusDbg】双击反汇行：行上有直接目标就跟过去，并记下离开的那一条。没有直接目标就拒绝，不跳。跟跳目标按钮、历史双击、跑到这里不改。编通待手测。仍欠完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-TO | CPU | 【NovusDbg】跟历史目标：历史行记下这一窗首条的直接目标。选中后点「跟历史目标」跟过去，并用来处记下这一窗。没有直接目标就拒绝。双击仍到这一窗。编通待手测。仍欠完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-BASE | CPU | 【NovusDbg】跟这段：光标放在带 base 的段行，点「跟这段」，同一个 Dump 工作台打开该基址。空选择子、不可读、或光标不在段行，底栏「这一段没有基址」。基址为 0 时工作台仍拒，文案仍是「Dump 基址无效」。改段寄存器、反汇、跟跳不改。编通待手测。仍欠 GDT 浏览器、改访问权。加厚 [fb-seg-regs-annotate.md](fb-cpu-virtual-disasm.md) |
| G-GRAPH-EDGE | CPU | 【NovusDbg】跟这条边：Graph 里选中一块，点「跟这条边」，反汇跟到这一块边上的地址。没有可跟的边、或没选中块，就拒绝。双击仍跟块入口。不画布。待你编译。仍欠：全模块巨图、可拖动画布。加厚 [fb-graph.md](fb-graph.md) |
| G-GRAPH-HERE | CPU | 【NovusDbg】选当前块：Graph 有基本块时，点「选当前块」，选中并滚到包住 tip 的那一块。tip 不在任何块里就拒绝，窗口不关。双击、跟这条边不改。待你编译。仍欠：全模块巨图、可拖动画布。加厚 [fb-graph.md](fb-graph.md) |
| G-CPU-FN | CPU | 【NovusDbg】记成函数：反汇里选中连续多行，点「记成函数」，这段进会话函数表。只选一行、中间断了、或窗底看不清结尾，就拒绝。已整段在函数里也拒绝。起点已在函数里则并进去。分析当前模块、Graph、找引用不改。待你编译。仍欠：无预算全进程、落盘分析库。加厚 [fb-xref.md](fb-xref.md) |
| G-CPU-FNMARK | CPU | 【NovusDbg】函数起点标「函」：会话函数表的起点落在当前反汇窗时，行首写「函」。CIP、跟跳箭头还在。不是起点不加。记成函数和分析当前模块后，当前窗马上更新。跟跳历史的指令文本不带「函」。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-FNENDMARK | CPU | 【NovusDbg】函数结尾标「尾」：会话函数段内最后一条（或开区间结尾落点）行首写「尾」；单指令函数写「函尾」。记成函数 / 分析当前函数·模块后当前窗马上更新。跟跳历史不带「尾」。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-FNANALYZE | CPU | 【NovusDbg】分析当前函数：反汇选中一行，右键「分析 → 分析当前函数」，按本行解析边界（会话表 / .pdata / 符号）写入会话函数表并标函/尾。无地址 / 未调试 / 解不出边界 → 底栏诚实失败。分析当前模块、记成函数不改。待你编译。仍欠：无预算全进程、落盘分析库。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-FNGO | CPU | 【NovusDbg】跟到起点：光标在会话函数里的一行，点「跟到起点」，反汇跟到该函数起点，来处记下这一行。没有函数、已经在起点、或这一行没有地址，就拒绝。记成函数、行首「函」、双击跟跳不改。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-FNEND | CPU | 【NovusDbg】跟到结尾：光标在会话函数里的一行，点「跟到结尾」，反汇跟到这段的开区间结尾，来处记下这一行。没有函数或这一行没有地址就拒绝。跟到起点、行首「函」、记成函数不改。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DROP | CPU | 【NovusDbg】去掉这条：选中一条跟跳历史，点「去掉这条」，只删这一条，反汇不动。历史是空的写「跟跳历史为空」。没选中写「请先选中历史」。清空历史仍清空全部。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-XREF-ONE | XREF | 【NovusDbg】复制这条：选中一条入边，点「复制这条」，剪贴板只有这一行。没选中或是提示行，写「请先选中入边」。复制入边、导出入边仍是整表。双击仍跟到源址。待你编译。仍欠：无预算全进程、落盘分析库。加厚 [fb-xref.md](fb-xref.md) |
| G-REG-VAL | REG | 【NovusDbg】复制这个值：光标放在 RIP/RSP/RAX～R15 行，点「复制这个值」，剪贴板只有这个十六进制值。不是这种行写「这一行没有寄存器值」。值为 0 也复制。复制寄存器仍是整份。跟这个值仍去 Dump。待你编译。仍欠：完整段描述符。加厚 [fb-regs-change-highlight.md](fb-cpu-virtual-disasm.md) |
| G-RECENT-DROP | CPU | 【NovusDbg】去掉最近：选中一条最近跟跳，点「去掉最近」，只删这一条，反汇不动。没选中写「请先选中最近跟跳」。已经不在列表里写「这条不在最近跟跳里」。双击仍跟跳。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-BM-DROP | BM | 【NovusDbg】去掉书签：选中一条书签，点「去掉书签」，只删这一条，反汇不动。没选中写「请先选中书签」。已经不在列表里写「这条不在书签里」。切换当前仍按反汇行切换。双击仍跟跳。待你编译。仍欠：持久化用户库。加厚 [fb-bookmarks-labels.md](fb-bookmarks-labels.md) |
| G-CPU-BYTES | CPU | 【NovusDbg】复制字节：选中一条反汇行，点「复制字节」，剪贴板只有这条指令的字节，空格分开。这一行没有地址写「这一行没有地址」。读不到写「这一行读不到」。解不出写「这一行解不出字节」。未调试写「请先进入调试」。复制选中仍是整行文字。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-GRAPH-ENTRY | GRAPH | 【NovusDbg】跟到入口：Graph 里选中一块，点「跟到入口」，反汇跟到这块的入口，窗口关掉。没选中写「请先选中一块」。没有入口写「这一块没有入口」。失败时窗口不关。双击仍跟入口。跟这条边仍跟边。待你编译。仍欠：全模块巨图、可拖动画布。加厚 [fb-graph.md](fb-graph.md) |
| G-PATCH-ROLL | PATCH | 【NovusDbg】回滚选中：闸停后选中一条补丁，点「回滚选中」，写回原来的字节，行上标已回滚。没选中或是提示行，写「请先选中补丁」。过滤之后仍回滚原来那一条，不按屏幕上的第几行。未闸停写「须闸停后才可回滚」。没有原字节写「无原字节可回滚（或已回滚）」。双击仍跟地址。待你编译。仍欠：跨会话、批量回滚、补丁文件。加厚 [fb-patch-rollback.md](fb-patch-rollback.md) |
| G-LBL-NAME | LBL | 【NovusDbg】复制名字：选中一条标签，点「复制名字」，剪贴板只有名字，不含地址。没选中写「请先选中标签」。没有名字写「这条标签没有名字」。复制仍是整表。双击仍跟地址。待你编译。仍欠：持久化用户库。加厚 [fb-bookmarks-labels.md](fb-bookmarks-labels.md) |
| G-CPU-ONE | CPU | 【NovusDbg】复制这条指令：选中一条跟跳历史，点「复制这条指令」，剪贴板只有那句指令，不带序号和地址。历史是空的写「跟跳历史为空」。没选中写「请先选中历史」。这一条没有指令写「这一条没有指令」。复制全部仍复制整份历史。去掉这条仍只删这一条。反汇不动。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-XREF-OUT | XREF | 【NovusDbg】跟出边：选中一条出边，点「跟出边」，反汇跟到这一行要去的地址；没有箭头就跟行首地址。没选中或是提示行，写「请先选中出边」。没有地址写「这一行没有地址」。未调试写「请先进入调试」。双击仍跟同一地址。复制出边仍是整表。待你编译。仍欠：无预算全进程、落盘分析库。加厚 [fb-xref.md](fb-xref.md) |
| G-BM-ADDR | BM | 【NovusDbg】复制这一址：选中一条书签，点「复制这一址」，剪贴板只有地址，标签和笔记不带上。没选中写「请先选中书签」。复制仍是整表。去掉书签仍只删这一条。双击仍跟跳。待你编译。仍欠：持久化用户库。加厚 [fb-bookmarks-labels.md](fb-bookmarks-labels.md) |
| G-PATCH-WAS | PATCH | 【NovusDbg】复制原字节：选中一条带 was: 的补丁，点「复制原字节」，剪贴板只有原来的字节。没选中或是提示行，写「请先选中补丁」。没有原字节写「这一行没有原字节」。回滚选中仍写回内存。复制仍是整份日志。待你编译。仍欠：跨会话、批量回滚、补丁文件。加厚 [fb-patch-rollback.md](fb-patch-rollback.md) |
| G-CPU-FROMCOPY | CPU | 【NovusDbg】复制来处：选中一条带「来自」的跟跳历史，点「复制来处」，剪贴板只有离开前的地址。历史是空的写「跟跳历史为空」。没选中写「请先选中历史」。没有来处写「这一条没有来处」。复制这条指令仍是那句指令。跟来处仍回到那一条。反汇不动。待你编译。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-BM-NOTE | BM | 【NovusDbg】复制笔记：选中一条书签，行上 // 后面有字时，点「复制笔记」，剪贴板只有这段笔记。没选中写「请先选中书签」。没有 // 或后面是空的，写「这本书签没有笔记」。复制这一址仍只复制地址。复制仍是整表。笔记列表的复制正文不改。待你编译。仍欠：持久化用户库。加厚 [fb-bookmarks-labels.md](fb-bookmarks-labels.md) |
| G-T0-PAUSE | T0 | 【NovusDbg】运行中暂停后再点步过或步入，底栏写「暂停后要先继续，才能单步」，这一步不执行。断点或首停上的步过、步入、继续不改。手测 OK（随 G-T0-WALK · 2026-12-17）。仍欠：步进全集。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-T2-BYTE | T2 | 【NovusDbg】停住后在 Dump 里点「写字节」，成功就记下原来的字节，补丁列表能选中这一条再「回滚选中」。底栏写「结论：已写入，可以回滚」。没在调试写「请先进入调试」。这块还没有地址写「这一块还没有地址」。读不到原来的字节仍写入，行上写没有原字节，回滚时沿用「无原字节可回滚」。汇编、NOP 的补丁记录不改。不新开 Dump 窗。手测 OK（随 G-T2-WALK · 2026-12-17）。仍欠：跨会话、批量回滚、补丁文件。加厚 [fb-patch-rollback.md](fb-patch-rollback.md) |
| G-T2-WALK | T2 | 【NovusDbg】层包：停住后寄存器对得上这一停；Dump 开着则跟当前指令。闸上「改寄存器」成功写「已改这个寄存器」，寄存器栏跟着改，不再叠「已停在当前指令」。Dump「写字节」成功写「已写入，可以回滚」，补丁列表选中这一条；「回滚选中」写「补丁已回滚」，反汇和开着的 Dump 跟回去。没开 Dump 不自动弹窗。跨会话补丁仍欠。手测 OK（用户 2026-12-17「测试通过」· **子集 / 非宿主改内存全集**）。仍欠：跨会话、批量回滚、多 Dump 窗。加厚 [fb-patch-rollback.md](fb-patch-rollback.md) · [fb-map-dump.md](fb-map-dump.md) |
| G-T0-REGS | T0 | 【NovusDbg】闸停、步过、步入、继续后再停，寄存器栏滚到 RIP/EIP 那一行，光标停在这一行，行底与反汇 CIP 同色。没有 RIP/EIP 行就不滚、不另写底栏。变化寄存器的黄底仍在，不盖 RIP 行。Dump 跟 CIP、反汇 ▶、软暂停说话不改。手测 OK（随 G-T0-WALK · 2026-12-17）。仍欠：步进全集。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-T4-FOLLOW | T4 | 【NovusDbg】点「跟跳目标」时，当前行没有 → 就改跟这一停（CIP 那一行）的目标。当前行有箭头仍跟当前行。CIP 也没有箭头，写「当前行无跟跳目标」。成功写「跟到跳转目标」。双击仍只跟点中的那一行。← →、跑到这里不改。手测 OK（随 G-T4-WALK · 2026-12-17）。仍欠：完整跟跳栈 GUI。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-T0-WALK | T0 | 【NovusDbg】层包：附加并进入调试后能闸停；反汇在 CIP，寄存器在 RIP/EIP，Dump 开着则跟当前指令。步过、步入、继续后再停，画面仍跟。运行中暂停，反汇停在当前指令；暂停失败写「暂停失败」。没有当前指令写「没有当前指令」。软暂停后再步过仍写「暂停后要先继续，才能单步」。已在闸上再点暂停只刷新画面。底栏总括「已停在当前指令」（跑到这里仍用原来那句）。命中断点选中、跟跳、扫表不改。手测 OK（用户 2026-12-17「T0 能走了」· **子集 / 非宿主步进全集**）。仍欠：步进全集。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-T5-WALK | T5 | 【NovusDbg】层包：T0–T4 已走通。停住后，眼前当前指令这一格能单独带走：光标在 RIP/EIP 行，点「复制这个值」，剪贴板只有这个十六进制，底栏一句「结论：已复制这一格」。不是这种行写「这一行没有寄存器值」。未闸停写「须闸停后才可复制」。值为 0 也复制。复制寄存器整份、复制字节、跟这个值、Dump 不改。不把每张表的每一列做成复制按钮。手测 OK（2026-12-19）。仍欠：宿主列头随意复制全集。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-X86-STOP | CPU | 【NovusDbg】64 位壳看 32 位或 Wow64：闸停后反汇是 32 位指令，寄存器是 EIP/ESP/EAX…，调用栈按 x86 走，栈槽 4 字节。64 位目标仍是 RIP。认不出位数写「看不出是 32 位还是 64 位」，不当成 64 位。手测 OK（2026-12-18）。模块列表见 G-MOD-WOW。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) · [fb-callstack.md](fb-callstack.md) |
| G-CPU-HEX | CPU | 【NovusDbg】反汇列址、RIP/寄存器、断点行、模块基址十六进制大写。指令助记符仍小写。手测 OK（2026-12-19）。**校准 G-REG-HEX（2026-12-21）**：切线程寄存器小写回归已修。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-REG-HEX | REG | 【自有】切视图线程 / `formatRegsFromContext` 统一 `fmtHex` 大写。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-REG-DBL | REG | 【NovusDbg】双击 RIP/EIP/通用寄存器 → 反汇跟跳（不改 CIP）。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-REG-CTX | REG | 【NovusDbg】寄存器右键子集：跟反汇/Dump/复制/扫/改这一格/FLAGS/导出/帮助 + coder_night 主题。待你编译。仍欠：宿主完整寄存器窗。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-REG-ALIAS | REG | 【自有】指令操作数 eax/ax/al… 归并亮 RAX（x86 亮 EAX）；改寄存器收 e* 与 r*；助记符 leave/串/cpuid 等按位数说明。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-SCROLL | CPU | 【NovusDbg】滚上去看 RIP 上面：懒加载上一页不跳页顶。CIP 浅琥珀底深色字，选中仍能读指令。中槽只留 ← → / 回到 CIP / 填址，其余跟跳进右键。手测 OK（2026-12-19）。**校准（2026-12-21）**：步进不再跟 ▶ 滚视口，见 G-CPU-STEPCENTER。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) · [fb-cip-highlight.md](fb-cpu-virtual-disasm.md) |
| G-CPU-STEPCENTER | CPU | 【自有】**推翻居中刀**：步进/闸停不自动滚到 CIP；钉当前视口顶址。要看 CIP →「回到 CIP」/ 跟跳 / 首次空窗。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-STEPSTABLE | CPU | 【自有】步过 CIP 仍在窗内只挪 ▶，禁止 `clear()` 整表闪屏；走出窗才重建。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-CIPTHIRD | CPU | 【自有】CIP/跟跳默认钉视口上约 1/3；ret/jmp/call 落地（行距>1 或出窗）强制钉点。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-COLS | CPU | 【自有】反汇四列：状态(▶/◇/→/函/尾) · 地址 · 反汇编 · 备注（按目标 JSON 持久化）。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-STEFROM | CPU | 【NovusDbg】步过/步入停到别处后，历史带来处=离开前 CIP；跟来处能回去。真停住不再整清栈（切线程仍清）。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-UP | CPU | 【NovusDbg】反汇已在列表顶时，滚轮上滚仍向前续解一页，不必先下滚再上滚。已在底时下滚同理。空页失败会开口，顶/底闩会松开。步过钉住高度不改。手测 OK（2026-12-19）。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-UX-XREF-PANE | CPU | 【自有】引用 Tab：模式+范围+找引用；入边/出边列表。分析模块、复制/导出进右键和「视图 → 引用」。空闲不占教程行；悬停人话。手测 OK（2026-12-19）。加厚 [fb-xref.md](fb-xref.md) |

- 2026-12-15 **编通待手测**：工具补丁日志导出同键 R-1501～1508。
- 2026-12-16 **编通待手测**：G-CPU-FROM。
- 2026-12-16 **编通待手测**：G-CPU-RUN。
- 2026-12-16 **编通待手测**：G-CPU-OUT。
- 2026-12-16 **编通待手测**：G-CPU-DBL。
- 2026-12-16 **编通待手测**：G-CPU-TO。
- 2026-12-16 **编通待手测**：G-CPU-BASE。
- 2026-12-17 **待你编译**：G-GRAPH-EDGE。
- 2026-12-17 **待你编译**：G-GRAPH-HERE。
- 2026-12-17 **待你编译**：G-CPU-FN。
- 2026-12-17 **待你编译**：G-CPU-FNMARK。
- 2026-12-21 **待你编译**：G-CPU-FNENDMARK。
- 2026-12-21 **待你编译**：G-CPU-FNANALYZE。
- 2026-12-21 **待你编译**：G-CPU-STEPCENTER。
- 2026-12-21 **待你编译**：G-CPU-STEPSTABLE。
- 2026-12-21 **待你编译**：G-CPU-CIPTHIRD。
- 2026-12-22 **待你编译**：G-CPU-COLS。
- 2026-12-21 **待你编译**：G-REG-DBL / G-REG-CTX。
- 2026-12-21 **待你编译**：G-CPU-STEFROM。
- 2026-12-17 **待你编译**：G-CPU-FNGO。
- 2026-12-17 **待你编译**：G-CPU-FNEND。
- 2026-12-17 **待你编译**：G-CPU-DROP。
- 2026-12-17 **待你编译**：G-XREF-ONE。
- 2026-12-17 **待你编译**：G-REG-VAL。
- 2026-12-17 **待你编译**：G-RECENT-DROP。
- 2026-12-17 **待你编译**：G-BM-DROP。
- 2026-12-17 **待你编译**：G-CPU-BYTES。
- 2026-12-17 **待你编译**：G-GRAPH-ENTRY。
- 2026-12-17 **待你编译**：G-PATCH-ROLL。
- 2026-12-17 **待你编译**：G-LBL-NAME。
- 2026-12-18 **待你编译**：G-UX-ANN-HINT。
- 2026-12-17 **待你编译**：G-CPU-ONE。
- 2026-12-17 **待你编译**：G-XREF-OUT。
- 2026-12-17 **待你编译**：G-BM-ADDR。
- 2026-12-17 **待你编译**：G-PATCH-WAS。
- 2026-12-17 **待你编译**：G-CPU-FROMCOPY。
- 2026-12-17 **待你编译**：G-BM-NOTE。
- 2026-12-18 **待你编译**：G-UX-CPU-HINT。
- 2026-12-17 **手测 OK**：G-T0-PAUSE（随层包）。
- 2026-12-17 **手测 OK**：G-T2-BYTE（随层包）。
- 2026-12-17 **手测 OK**：G-T2-WALK（用户「测试通过」）。
- 2026-12-17 **手测 OK**：G-T0-REGS（随层包）。
- 2026-12-17 **手测 OK**：G-T4-FOLLOW（随 G-T4-WALK）。
- 2026-12-17 **手测 OK**：G-T0-WALK（用户「T0 能走了」）。
- 2026-12-19 **手测 OK**：G-T5-WALK。
- 2026-12-18 **手测 OK**：G-X86-STOP。
- 2026-12-19 **手测 OK**：G-CPU-HEX。
- 2026-12-19 **手测 OK**：G-CPU-SCROLL。
- 2026-12-19 **手测 OK**：G-CPU-UP。
- 2026-12-19 **手测 OK**：G-UX-XREF-PANE。
- 2026-12-19 **手测 OK**：G-UX-VIEW-MENU（前 10 挂根，禁 `1–10` 壳）。
- 2026-12-19 **手测 OK**：G-CPU-PAGE。
- 2026-12-19 **待你编译**：G-XREF-JUMP。
- 2026-12-19 **待你编译**：G-XREF-HEX。
- 2026-12-19 **待你编译**：G-CPU-DOCK-PAGE。
- 2026-12-19 **待你编译**：G-CPU-XMOD-GO。
- 2026-12-19 **待你编译**：G-CPU-DOCK-CIP。
- 2026-12-19 **待你编译**：G-CPU-XMOD-LIST。
- 2026-12-19 **待你编译**：G-CPU-DOCK-FOCUS。
- 2026-12-19 **待你编译**：G-CPU-XMOD-PROC。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CANVAS。
- 2026-12-19 **待你编译**：G-CPU-XMOD-NODE。
- 2026-12-19 **待你编译**：G-CPU-XMOD-SAVE。
- 2026-12-19 **待你编译**：G-CPU-XMOD-DEEP。
- 2026-12-19 **待你编译**：G-CPU-XMOD-EXPORT。
- 2026-12-19 **待你编译**：G-CPU-XMOD-PAGE。
- 2026-12-19 **待你编译**：G-CPU-XMOD-REOPEN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-EXEC。
- 2026-12-19 **待你编译**：G-CPU-XMOD-BANK。
- 2026-12-19 **待你编译**：G-CPU-XMOD-IAT。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CLEAR。
- 2026-12-19 **待你编译**：G-CPU-XMOD-ENTRY。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CFG。
- 2026-12-19 **待你编译**：G-CPU-XMOD-MODF。
- 2026-12-19 **待你编译**：G-CPU-XMOD-STRIDE。
- 2026-12-19 **待你编译**：G-CPU-XMOD-THR。
- 2026-12-19 **待你编译**：G-CPU-XMOD-EXP16。
- 2026-12-19 **待你编译**：G-CPU-XMOD-FIND。
- 2026-12-19 **待你编译**：G-CPU-XMOD-DUMP。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CFGN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-MODN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-EDGEN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-BANKN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-COPY。
- 2026-12-19 **待你编译**：G-CPU-XMOD-SORT。
- 2026-12-19 **待你编译**：G-CPU-XMOD-BANKRO。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CIP。
- 2026-12-19 **待你编译**：G-CPU-XMOD-ONLYX。
- 2026-12-19 **待你编译**：G-CPU-XMOD-ONLYL。
- 2026-12-19 **待你编译**：G-CPU-XMOD-IATN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-HOT。
- 2026-12-19 **待你编译**：G-CPU-XMOD-FOLLOW。
- 2026-12-19 **待你编译**：G-CPU-XMOD-FROM。
- 2026-12-19 **待你编译**：G-CPU-XMOD-STAT。
- 2026-12-19 **待你编译**：G-CPU-XMOD-FOCUS。
- 2026-12-19 **待你编译**：G-CPU-XMOD-DEPTH2。
- 2026-12-19 **待你编译**：G-CPU-XMOD-NODF。
- 2026-12-19 **待你编译**：G-CPU-XMOD-TLSN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CLRALL。
- 2026-12-19 **待你编译**：G-CPU-XMOD-NODEGO。
- 2026-12-19 **待你编译**：G-CPU-XMOD-PAGE2。
- 2026-12-19 **待你编译**：G-CPU-XMOD-BACK。
- 2026-12-19 **待你编译**：G-CPU-XMOD-WIREC。
- 2026-12-19 **待你编译**：G-CPU-XMOD-STATF。
- 2026-12-19 **待你编译**：G-CPU-XMOD-FIT。
- 2026-12-19 **待你编译**：G-CPU-XMOD-THRN。
- 2026-12-19 **待你编译**：G-CPU-XMOD-LISTC。
- 2026-12-19 **待你编译**：G-CPU-XMOD-RESET。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CFGN2。
- 2026-12-19 **待你编译**：G-CPU-XMOD-HL。
- 2026-12-19 **待你编译**：G-CPU-XMOD-SYNC。
- 2026-12-19 **待你编译**：G-CPU-XMOD-ZOOM。
- 2026-12-19 **待你编译**：G-CPU-XMOD-EDGEN2。
- 2026-12-19 **待你编译**：G-CPU-XMOD-CALLP。
- 2026-12-20 **待你编译**：G-CPU-XMOD-FALL。
- 2026-12-20 **待你编译**：G-CPU-XMOD-NODCLICK。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-FALLE。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STRIDE2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DEPTH3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-LIN。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP32。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-IATN2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-TLSN2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SELCOPY。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CLRS。
- 2026-12-20 **待你编译**：G-CPU-XMOD-THRN2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-ENTER。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-KIND。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STRIDE3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N。
- 2026-12-20 **待你编译**：G-CPU-XMOD-KINDF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-FROMGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STATK。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SHIFTGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-WIREK。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N。
- 2026-12-20 **待你编译**：G-CPU-XMOD-ZOOM%。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BBCNT。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BBF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP40。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DEG。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STRIDE4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-IATN3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-THRN3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-TLSN3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PRED。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HUI。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HUIF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYBB。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DOM1。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DOMF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP48。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DOMGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYDOM。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DOMW。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HUIGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SORTDOM。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N3。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SORTHUI。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYHUI。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP56。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MHUI。
- 2026-12-20 **待你编译**：G-CPU-XMOD-RETK。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STOPF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STOPGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYSTOP。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SORTSTOP。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP64。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STOPW。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BBST。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN9。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN9。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-STRIDE5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BBSIZE。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DOMCH。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK9。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CHAINGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYCH。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-IATN4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-THRN4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-TLSN4。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SORTBB。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYBBST。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN10。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN10。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP72。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK10。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CHAINREV。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PREDGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN9。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE9。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYREV。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BBGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N5。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK11。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXECN。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYPRED。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN11。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN11。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP80。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE10。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CHAINHL。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN10。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK12。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PREDHL。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE11。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DEGGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N6。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN12。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN12。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP88。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK13。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN11。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DEGHL。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYDEG。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE12。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXECN2。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SORTDEG。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN13。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN13。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP96。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK14。
- 2026-12-20 **待你编译**：G-CPU-XMOD-OUTGO。
- 2026-12-20 **待你编译**：G-CPU-XMOD-COPYOUT。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L1N7。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN12。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE13。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BACK8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-SORTOUT。
- 2026-12-20 **待你编译**：G-CPU-XMOD-OUTHL。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L2N8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-CFGN14。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EDGEN14。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXP104。
- 2026-12-20 **待你编译**：G-CPU-XMOD-HOT9。
- 2026-12-20 **待你编译**：G-CPU-XMOD-BANK15。
- 2026-12-20 **待你编译**：G-CPU-XMOD-DEGF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-OUTF。
- 2026-12-20 **待你编译**：G-CPU-XMOD-L3N8。
- 2026-12-20 **待你编译**：G-CPU-XMOD-PAGE14。
- 2026-12-20 **待你编译**：G-CPU-XMOD-MODN13。
- 2026-12-20 **待你编译**：G-CPU-XMOD-EXECN3。

| ID | 域 | 要点 |
|----|----|------|
| G-UX-VIEW-MENU | CPU | 【自有】顶栏「视图」按模块分层；前 10 挂语义根，超出才 `续·11–20`。手测 OK（2026-12-19）。加厚 [fb-meta-shell.md](fb-meta-shell.md) |
| G-CPU-PAGE | CPU | 【自有】首窗上 512 + CIP 起 1024；近边预加载续 512（有意加厚；**非** NovusDbg 整模块虚拟表）。步过 CIP 出窗重建钉住；仍在窗内就地挪 >>，出视口也 EnsureVisible。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |

## 待办

### 宿主对齐（可按缺口）

| ID | 域 | 要点 |
|----|----|------|
| G-CPU-VIRT | CPU | 【砍·换主场】原路线 C 第一层（Lab 虚拟滚试验）。2026-12-22：调试 GUI 改 **NovusDbg 原树扩展**，本项不进对齐完成。见 [novusdbg-ux-1to1.md](../arch/novusdbg-ux-1to1.md) |
| G-UX-CPU-PANE | CPU | 【砍·换主场】Lab 四分格仿宿主。同日降级，不开。见 [novusdbg-ux-1to1.md](../arch/novusdbg-ux-1to1.md) |
| G-NAV-PANEL | CPU | 【NovusDbg】跟跳历史常驻反汇上方（三列）。待你编译。已加厚见 G-CPU-DOCK。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-NAV-TREE | CPU | 【NovusDbg】跟跳树：来处对上更早窗址则嵌套；双击/←→ 不改。待你编译。仍欠：跨模块图。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK | CPU | 【NovusDbg】反汇「窗」→ QDockWidget；闸停同步主列表；双击跟址。待你编译。已加厚见 SCROLL/MOD。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK-SCROLL | CPU | 【NovusDbg】Dock 反汇顶/底滚续解，续后钉住可见行。待你编译。已加厚见 PAGE。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK-MOD | CPU | 【NovusDbg】Dock 标题带 CIP 模块短名。待你编译。已加厚见 XMOD。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK-CACHE | CPU | 【NovusDbg】Dock 续解 pin 钉住；「跟主」清 pin。待你编译。已加厚见 PAGE。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK-PAGE | CPU | 【NovusDbg】Dock 续解只写 Dock 页（脱钩）；主列表不动；「跟主」清脱钩。待你编译。已加厚见 CIP。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK-CIP | CPU | 【NovusDbg】脱钩 Dock 仍刷 CIP ▶；标题「CIP」滚到该行。待你编译。已加厚见 FOCUS。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-DOCK-FOCUS | CPU | 【NovusDbg】脱钩点选标 ◇，不跟主选中。待你编译。已加厚见 XMOD-PROC。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD | CPU | 【NovusDbg】Dock 显示窗内跨模块跟跳 A→B。待你编译。已加厚见 XMOD-GO/LIST。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-GO | CPU | 【NovusDbg】点「跨模」菜单跟到 A→B 目标。待你编译。已加厚见 LIST。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-LIST | CPU | 【NovusDbg】Dock 底跨模边表双击跟目标（页内最多 16）。待你编译。已加厚见 PROC。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PROC | CPU | 【NovusDbg】「全跨」按模块表抽样反汇汇总跨模边（≤24 模 / ≤64 边）。待你编译。已加厚见 CANVAS。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CANVAS | CPU | 【NovusDbg】全跨弹窗圆排布画布；双击边跟目标；可拖/缩放。待你编译。已加厚见 NODE。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-NODE | CPU | 【NovusDbg】画布模块节点可拖，边随动。待你编译。已加厚见 SAVE。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SAVE | CPU | 【NovusDbg】全跨画布节点坐标 QSettings 落盘/恢复。待你编译。已加厚见 DEEP。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEEP | CPU | 【NovusDbg】全跨每模入口+1/3+2/3 三探针。待你编译。已加厚见 EXPORT。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXPORT | CPU | 【NovusDbg】全跨导出探针。待你编译。已加厚见 EXP16。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE | CPU | 【NovusDbg】全跨 4K 页踏进。待你编译。已加厚见 PAGE2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-REOPEN | CPU | 【自有】「再看」打开上次全跨结果不重扫。待你编译。已加厚见 BANK。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXEC | CPU | 【NovusDbg】全跨可执行区段踏进。待你编译。已加厚见 STRIDE。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STRIDE | CPU | 【NovusDbg】EXEC 踏进 0x200、每模≤96。待你编译。已加厚见 STRIDE2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK | CPU | 【自有】全跨并入边库；「边库」打开。待你编译。已加厚见 BANKN。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-IAT | CPU | 【NovusDbg】全跨 IAT 槽读指针合成跨模边。待你编译。已加厚见 IATN。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CLEAR | CPU | 【自有】「清库」删边库。待你编译。已加厚见 CLRALL。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-ENTRY | CPU | 【NovusDbg】全跨 PE 入口 + TLS 探针。待你编译。已加厚见 TLSN。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFG | CPU | 【NovusDbg】全跨吸收同模跟跳边（CFG 子集）。待你编译。已加厚见 CFGN。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN | CPU | 【NovusDbg】同模 CFG 边上限。待你编译。已加厚见 CFGN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODF | CPU | 【自有】弹窗「本模/全部」按 CIP 模筛边。待你编译。已加厚见 FIND。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-THR | CPU | 【NovusDbg】全跨后再解线程 CIP。待你编译。已加厚见 THRN。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP16 | CPU | 【NovusDbg】导出探针前 16。待你编译。已加厚见 EXP32。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FIND | CPU | 【自有】弹窗搜边子串滤表+线。待你编译。仍欠：正则。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DUMP | CPU | 【自有】弹窗导出可见边 txt。待你编译。已加厚见 COPY。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN | CPU | 【NovusDbg】全跨扫模≤24。待你编译。已加厚见 MODN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN | CPU | 【NovusDbg】跨模边上限。待你编译。已加厚见 EDGEN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANKN | CPU | 【自有】边库≤1000。待你编译。已加厚见 BANK2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPY | CPU | 【自有】可见边复制剪贴板。待你编译。已加厚见 SELCOPY。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORT | CPU | 【自有】弹窗按目标址排序。待你编译。仍欠：多列。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANKRO | CPU | 【自有】再看/边库只读打开不回写。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CIP | CPU | 【NovusDbg】全跨先解当前 CIP。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-ONLYX | CPU | 【自有】弹窗仅跨模。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-ONLYL | CPU | 【自有】弹窗仅同模 CFG。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-IATN | CPU | 【NovusDbg】IAT 合成边每模≤48。待你编译。已加厚见 IATN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT | CPU | 【NovusDbg】CIP±0x200/±0x400 邻域探针。待你编译。已加厚见 HOT2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FOLLOW | CPU | 【NovusDbg】边目标再解一层≤40。待你编译。已加厚见 L1N。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FROM | CPU | 【自有】弹窗按来源址排序。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STAT | CPU | 【自有】弹窗顶栏跨模/同模计数。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FOCUS | CPU | 【自有】全跨 HOT 并入 Dock 焦点/钉址。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEPTH2 | CPU | 【NovusDbg】FOLLOW 二层≤24。待你编译。已加厚见 L2N/DEPTH3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-NODF | CPU | 【自有】筛后藏无边画布节点。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-TLSN | CPU | 【NovusDbg】TLS 探针≤8。待你编译。已加厚见 TLSN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CLRALL | CPU | 【自有】清库并清再看缓存。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-NODEGO | CPU | 【自有】画布节点双击跟跳。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE2 | CPU | 【NovusDbg】页踏每模≤40。待你编译。已加厚见 PAGE3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK | CPU | 【NovusDbg】FOLLOW 目标再向前解 8。待你编译。已加厚见 BACK2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-WIREC | CPU | 【自有】跨模蓝/同模绿线色。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STATF | CPU | 【自有】筛后顶栏动态计数。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FIT | CPU | 【自有】筛后 fitInView。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-THRN | CPU | 【NovusDbg】线程 CIP≤48。待你编译。已加厚见 THRN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-LISTC | CPU | 【自有】表行跨模蓝/同模绿。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-RESET | CPU | 【自有】画布圆排布复位。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN2 | CPU | 【NovusDbg】同模 CFG 边≤240。待你编译。已加厚见 CFGN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HL | CPU | 【自有】选中表行橙粗高亮线。待你编译。已加厚见 SYNC。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SYNC | CPU | 【自有】单击画布线选中表行。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-ZOOM | CPU | 【自有】弹窗 +/− 缩放画布。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN2 | CPU | 【NovusDbg】跨模边≤400。待你编译。已加厚见 EDGEN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CALLP | CPU | 【NovusDbg】call 目标优先 follow。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FALL | CPU | 【NovusDbg】跟跳边后下一条线性址落空 follow（BB 子集）。待你编译。已加厚见 FALLE。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-NODCLICK | CPU | 【自有】单击画布节点筛该模。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK2 | CPU | 【自有】边库≤1500。待你编译。已加厚见 BANK3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FALLE | CPU | 【NovusDbg】同模落空记 CFG 边 from→fall。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STRIDE2 | CPU | 【NovusDbg】EXEC 0x100 / 每模≤128。待你编译。已加厚见 STRIDE3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEPTH3 | CPU | 【NovusDbg】FOLLOW 三层≤16；队列≤96。待你编译。仍欠：更深。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-LIN | CPU | 【NovusDbg】连续指令同模线性 CFG 边（非 ret/jmp）。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN3 | CPU | 【NovusDbg】同模 CFG≤320。待你编译。已加厚见 CFGN4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN3 | CPU | 【NovusDbg】跨模边≤500。待你编译。已加厚见 EDGEN4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN2 | CPU | 【NovusDbg】全跨扫模≤32。待你编译。已加厚见 MODN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP32 | CPU | 【NovusDbg】导出探针前 32。待你编译。已加厚见 EXP40。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE3 | CPU | 【NovusDbg】页踏每模≤64。待你编译。已加厚见 PAGE4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-IATN2 | CPU | 【NovusDbg】IAT 每模≤64。待你编译。已加厚见 IATN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-TLSN2 | CPU | 【NovusDbg】TLS 探针≤16。待你编译。已加厚见 TLSN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK2 | CPU | 【NovusDbg】FOLLOW 目标前向解≤16。待你编译。已加厚见 BACK3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SELCOPY | CPU | 【自有】复制优先选中边。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CLRS | CPU | 【自有】弹窗一键清筛。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-THRN2 | CPU | 【NovusDbg】线程 CIP≤64。待你编译。已加厚见 THRN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-ENTER | CPU | 【自有】边表回车跟跳。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT2 | CPU | 【NovusDbg】CIP 邻域±0x100..400。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK3 | CPU | 【自有】边库≤2000。待你编译。仍欠：按模索引。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-KIND | CPU | 【自有】边标〔跳〕〔落〕〔线〕〔导〕。待你编译。已加厚见 KINDF。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STRIDE3 | CPU | 【NovusDbg】EXEC 0x80 / 每模≤160。待你编译。已加厚见 STRIDE4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N | CPU | 【NovusDbg】FOLLOW 一层≤56。待你编译。已加厚见 L1N2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-KINDF | CPU | 【自有】弹窗跳/落/线/导种类筛。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-FROMGO | CPU | 【自有】跟选中边来源址。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN4 | CPU | 【NovusDbg】同模 CFG≤400。待你编译。已加厚见 CFGN5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STATK | CPU | 【自有】顶栏跳/落/线/导计数。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SHIFTGO | CPU | 【自有】Shift+回车跟来源址。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN4 | CPU | 【NovusDbg】跨模边≤600。待你编译。已加厚见 EDGEN5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-WIREK | CPU | 【自有】线/表行按跳落线导上色。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N | CPU | 【NovusDbg】FOLLOW 二层≤36。待你编译。已加厚见 L2N2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN3 | CPU | 【NovusDbg】全跨扫模≤40。待你编译。已加厚见 MODN4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N | CPU | 【NovusDbg】FOLLOW 三层≤24。待你编译。已加厚见 L3N2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-ZOOM% | CPU | 【自有】画布缩放百分比（滚轮/±/适配/复位刷新）。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK4 | CPU | 【NovusDbg】边库≤2500。待你编译。已加厚见 BANK5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BBCNT | CPU | 【NovusDbg】顶栏块起点计数（跳/落目标去重）。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT3 | CPU | 【NovusDbg】CIP 邻域±0x80×8。待你编译。已加厚见 HOT4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN5 | CPU | 【NovusDbg】同模 CFG≤480。待你编译。已加厚见 CFGN6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BBF | CPU | 【自有】种类筛「块」=跳∪落。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN5 | CPU | 【NovusDbg】跨模边≤720。待你编译。已加厚见 EDGEN6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE4 | CPU | 【NovusDbg】页踏≤80/模。待你编译。已加厚见 PAGE5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP40 | CPU | 【NovusDbg】每模导出探针≤40。待你编译。已加厚见 EXP48。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN4 | CPU | 【NovusDbg】全跨扫模≤48。待你编译。已加厚见 MODN5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEG | CPU | 【自有】节点悬停出度/入度。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N2 | CPU | 【NovusDbg】FOLLOW 一层≤64。待你编译。已加厚见 L1N3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N2 | CPU | 【NovusDbg】FOLLOW 二层≤48。待你编译。已加厚见 L2N3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STRIDE4 | CPU | 【NovusDbg】EXEC 踏进 0x40≤200/模。待你编译。已加厚见 STRIDE5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N2 | CPU | 【NovusDbg】FOLLOW 三层≤32。待你编译。已加厚见 L3N3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK5 | CPU | 【NovusDbg】边库≤3000。待你编译。已加厚见 BANK6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK3 | CPU | 【NovusDbg】FOLLOW 目标前向解≤24。待你编译。已加厚见 BACK4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-IATN3 | CPU | 【NovusDbg】IAT 每模≤80。待你编译。已加厚见 IATN4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-THRN3 | CPU | 【NovusDbg】线程 CIP≤80。待你编译。已加厚见 THRN4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-TLSN3 | CPU | 【NovusDbg】TLS 探针≤24。待你编译。已加厚见 TLSN4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PRED | CPU | 【NovusDbg】顶栏汇合点计数（跳/落入边≥2）。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HUI | CPU | 【自有】汇合边标〔汇〕+橙色。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HUIF | CPU | 【自有】种类筛「汇」。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN6 | CPU | 【NovusDbg】同模 CFG≤560。待你编译。已加厚见 CFGN7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN6 | CPU | 【NovusDbg】跨模边≤840。待你编译。已加厚见 EDGEN7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN5 | CPU | 【NovusDbg】全跨扫模≤56。待你编译。已加厚见 MODN6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYBB | CPU | 【自有】复制可见块起点址。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DOM1 | CPU | 【NovusDbg】汇合点主入边〔主〕+红（from 最小）。待你编译。仍欠：真 idom。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DOMF | CPU | 【自有】种类筛「主」。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE5 | CPU | 【NovusDbg】页踏≤96/模。待你编译。已加厚见 PAGE6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP48 | CPU | 【NovusDbg】每模导出探针≤48。待你编译。已加厚见 EXP56。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK6 | CPU | 【NovusDbg】边库≤3500。待你编译。已加厚见 BANK7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DOMGO | CPU | 【自有】跟主入边目标。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYDOM | CPU | 【自有】复制可见主址。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DOMW | CPU | 【自有】〔主〕画布线加粗。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N3 | CPU | 【NovusDbg】FOLLOW 二层≤56。待你编译。已加厚见 L2N4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N3 | CPU | 【NovusDbg】FOLLOW 三层≤40。待你编译。已加厚见 L3N4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN7 | CPU | 【NovusDbg】同模 CFG≤640。待你编译。已加厚见 CFGN8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HUIGO | CPU | 【自有】跟汇合边目标。待你编译。仍欠：BB·支配树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORTDOM | CPU | 【自有】〔主〕置顶排序。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN7 | CPU | 【NovusDbg】跨模边≤960。待你编译。已加厚见 EDGEN8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN6 | CPU | 【NovusDbg】全跨扫模≤64。待你编译。已加厚见 MODN7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N3 | CPU | 【NovusDbg】FOLLOW 一层≤72。待你编译。已加厚见 L1N4。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORTHUI | CPU | 【自有】〔汇〕置顶排序。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYHUI | CPU | 【自有】复制可见汇址。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK7 | CPU | 【NovusDbg】边库≤4000。待你编译。已加厚见 BANK8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE6 | CPU | 【NovusDbg】页踏≤112/模。待你编译。已加厚见 PAGE7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP56 | CPU | 【NovusDbg】每模导出探针≤56。待你编译。已加厚见 EXP64。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MHUI | CPU | 【自有】主∪汇合筛。待你编译。仍欠：真 idom。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-RETK | CPU | 【自有】ret/jmp 〔停〕BB 终点。待你编译。仍欠：完整 BB 切分。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STOPF | CPU | 【自有】停边筛。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN8 | CPU | 【NovusDbg】同模 CFG≤720。待你编译。已加厚见 CFGN9。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN8 | CPU | 【NovusDbg】跨模边≤1120。待你编译。已加厚见 EDGEN9。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK4 | CPU | 【NovusDbg】前向解≤32。待你编译。已加厚见 BACK5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT4 | CPU | 【NovusDbg】CIP 邻域±0x40×10。待你编译。已加厚见 HOT5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STOPGO | CPU | 【自有】跟停边目标。待你编译。仍欠：完整 BB 切分。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYSTOP | CPU | 【自有】复制可见停址。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORTSTOP | CPU | 【自有】〔停〕置顶排序。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN7 | CPU | 【NovusDbg】全跨扫模≤72。待你编译。已加厚见 MODN8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE7 | CPU | 【NovusDbg】页踏≤128/模。待你编译。已加厚见 PAGE8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK8 | CPU | 【NovusDbg】边库≤4500。待你编译。已加厚见 BANK9。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP64 | CPU | 【NovusDbg】每模导出探针≤64。待你编译。已加厚见 EXP72。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STOPW | CPU | 【自有】〔停〕边加粗。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BBST | CPU | 【自有】块∪停合筛。待你编译。仍欠：完整 BB 切分。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN9 | CPU | 【NovusDbg】同模 CFG≤800。待你编译。已加厚见 CFGN10。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN9 | CPU | 【NovusDbg】跨模边≤1280。待你编译。已加厚见 EDGEN10。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N4 | CPU | 【NovusDbg】FOLLOW 二层≤64。待你编译。已加厚见 L2N5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N4 | CPU | 【NovusDbg】FOLLOW 三层≤48。待你编译。已加厚见 L3N5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-STRIDE5 | CPU | 【NovusDbg】EXEC 0x20 / ≤240。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BBSIZE | CPU | 【自有】块起点均距提示。待你编译。仍欠：真 BB 长度。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DOMCH | CPU | 【自有】〔主〕链最长跳数。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N4 | CPU | 【NovusDbg】FOLLOW 一层≤80。待你编译。已加厚见 L1N5。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK9 | CPU | 【NovusDbg】边库≤5000。待你编译。已加厚见 BANK10。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN8 | CPU | 【NovusDbg】全跨扫模≤80。待你编译。已加厚见 MODN9。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE8 | CPU | 【NovusDbg】页踏≤144/模。待你编译。已加厚见 PAGE9。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CHAINGO | CPU | 【自有】沿〔主〕链跟到尽头。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYCH | CPU | 【自有】复制〔主〕链址序列。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK5 | CPU | 【NovusDbg】前向解≤40。待你编译。已加厚见 BACK6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT5 | CPU | 【NovusDbg】CIP 邻域±0x20×12。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-IATN4 | CPU | 【NovusDbg】每模 IAT≤96。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-THRN4 | CPU | 【NovusDbg】线程 CIP≤96。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-TLSN4 | CPU | 【NovusDbg】每模 TLS≤32。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORTBB | CPU | 【自有】〔跳〕〔落〕置顶排序。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYBBST | CPU | 【自有】复制可见块∪停址。待你编译。仍欠：完整 BB 切分。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN10 | CPU | 【NovusDbg】同模 CFG≤900。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN10 | CPU | 【NovusDbg】跨模边≤1440。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP72 | CPU | 【NovusDbg】每模导出探针≤72。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK10 | CPU | 【NovusDbg】边库≤5500。待你编译。已加厚见 BANK11。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CHAINREV | CPU | 【自有】沿〔主〕链逆走到根。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PREDGO | CPU | 【自有】跟入边来源（主/汇优先）。待你编译。仍欠：真 idom。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N5 | CPU | 【NovusDbg】FOLLOW 二层≤72。待你编译。已加厚见 L2N6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N5 | CPU | 【NovusDbg】FOLLOW 三层≤56。待你编译。已加厚见 L3N6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN9 | CPU | 【NovusDbg】全跨扫模≤88。待你编译。已加厚见 MODN10。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE9 | CPU | 【NovusDbg】页踏≤160/模。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYREV | CPU | 【自有】复制〔主〕逆链址（根→目标）。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BBGO | CPU | 【自有】跟块起点。待你编译。仍欠：完整 BB 切分。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N5 | CPU | 【NovusDbg】FOLLOW 一层≤88。待你编译。已加厚见 L1N6。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK11 | CPU | 【NovusDbg】边库≤6000。待你编译。已加厚见 BANK12。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK6 | CPU | 【NovusDbg】前向解≤48。待你编译。已加厚见 BACK7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXECN | CPU | 【NovusDbg】EXEC 每模≤280。待你编译。已加厚见 EXECN2。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYPRED | CPU | 【自有】复制目标全部可见入边来源。待你编译。仍欠：真 idom。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN11 | CPU | 【NovusDbg】同模 CFG≤1000。待你编译。已加厚见 CFGN12。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN11 | CPU | 【NovusDbg】跨模边≤1600。待你编译。已加厚见 EDGEN12。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP80 | CPU | 【NovusDbg】每模导出探针≤80。待你编译。已加厚见 EXP88。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT6 | CPU | 【NovusDbg】CIP 邻域±0x10×16。待你编译。已加厚见 HOT7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE10 | CPU | 【NovusDbg】页踏≤176/模。待你编译。已加厚见 PAGE11。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CHAINHL | CPU | 【自有】「链亮」高亮〔主〕链边。待你编译。仍欠：真 idom 树。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN10 | CPU | 【NovusDbg】全跨扫模≤96。待你编译。已加厚见 MODN11。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK12 | CPU | 【NovusDbg】边库≤6500。待你编译。已加厚见 BANK13。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N6 | CPU | 【NovusDbg】FOLLOW 二层≤80。待你编译。已加厚见 L2N7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PREDHL | CPU | 【自有】「入亮」高亮目标全部可见入边。待你编译。仍欠：真 idom。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N6 | CPU | 【NovusDbg】FOLLOW 三层≤64。待你编译。已加厚见 L3N7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE11 | CPU | 【NovusDbg】页踏≤192/模。待你编译。已加厚见 PAGE12。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEGGO | CPU | 【自有】跟可见入度最高目标。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N6 | CPU | 【NovusDbg】FOLLOW 一层≤96（队列≤272）。待你编译。已加厚见 L1N7。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN12 | CPU | 【NovusDbg】同模 CFG≤1120。待你编译。已加厚见 CFGN13。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN12 | CPU | 【NovusDbg】跨模边≤1760。待你编译。已加厚见 EDGEN13。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP88 | CPU | 【NovusDbg】每模导出探针≤88。待你编译。已加厚见 EXP96。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT7 | CPU | 【NovusDbg】CIP 邻域±0x10×20。待你编译。已加厚见 HOT8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK13 | CPU | 【NovusDbg】边库≤7000。待你编译。已加厚见 BANK14。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN11 | CPU | 【NovusDbg】全跨扫模≤104。待你编译。已加厚见 MODN12。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEGHL | CPU | 【自有】「密亮」高亮入度最高目标入边。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYDEG | CPU | 【自有】复制入度 Top12 目标。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N7 | CPU | 【NovusDbg】FOLLOW 二层≤88。待你编译。已加厚见 L2N8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK7 | CPU | 【NovusDbg】前向解≤56。待你编译。已加厚见 BACK8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE12 | CPU | 【NovusDbg】页踏≤208/模。待你编译。已加厚见 PAGE13。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXECN2 | CPU | 【NovusDbg】EXEC 每模≤320。待你编译。已加厚见 EXECN3。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORTDEG | CPU | 【自有】按目标入度降序排表。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N7 | CPU | 【NovusDbg】FOLLOW 三层≤72。待你编译。已加厚见 L3N8。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN13 | CPU | 【NovusDbg】同模 CFG≤1240。待你编译。已加厚见 CFGN14。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN13 | CPU | 【NovusDbg】跨模边≤1920。待你编译。已加厚见 EDGEN14。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP96 | CPU | 【NovusDbg】每模导出探针≤96。待你编译。已加厚见 EXP104。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT8 | CPU | 【NovusDbg】CIP 邻域±0x10×24。待你编译。已加厚见 HOT9。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK14 | CPU | 【NovusDbg】边库≤7500。待你编译。已加厚见 BANK15。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-OUTGO | CPU | 【自有】跟可见出度最高来源。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-COPYOUT | CPU | 【自有】复制出度 Top12 来源。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L1N7 | CPU | 【NovusDbg】FOLLOW 一层≤104（队列≤288）。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN12 | CPU | 【NovusDbg】全跨扫模≤112。待你编译。已加厚见 MODN13。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE13 | CPU | 【NovusDbg】页踏≤224/模。待你编译。已加厚见 PAGE14。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BACK8 | CPU | 【NovusDbg】前向解≤64。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-SORTOUT | CPU | 【自有】按来源出度降序排表。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-OUTHL | CPU | 【自有】「散亮」高亮出度最高来源出边。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L2N8 | CPU | 【NovusDbg】FOLLOW 二层≤96。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-CFGN14 | CPU | 【NovusDbg】同模 CFG≤1360。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EDGEN14 | CPU | 【NovusDbg】跨模边≤2080。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXP104 | CPU | 【NovusDbg】每模导出探针≤104。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-HOT9 | CPU | 【NovusDbg】CIP 邻域±0x10×28。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-BANK15 | CPU | 【NovusDbg】边库≤8000。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-DEGF | CPU | 【自有】只看目标入度≥2 边。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-OUTF | CPU | 【自有】只看来源出度≥2 边。待你编译。仍欠：真 CFG 度分析。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-L3N8 | CPU | 【NovusDbg】FOLLOW 三层≤80。待你编译。仍欠：BB·支配。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-PAGE14 | CPU | 【NovusDbg】页踏≤240/模。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-MODN13 | CPU | 【NovusDbg】全跨扫模≤120。待你编译。仍欠：全模。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-CPU-XMOD-EXECN3 | CPU | 【NovusDbg】EXEC 每模≤360。待你编译。仍欠：全映像穷举。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-XREF-JUMP | CPU | 【自有】找引用后双击：反汇选中目标行并标「◇」，不依赖 CIP 高亮。待你编译（手测收口）。加厚 [fb-xref.md](fb-xref.md) |
| G-XREF-HEX | CPU | 【自有】引用入边/出边与相关底栏址大写；寄存器栏沿用大写。待你编译（手测收口）。加厚 [fb-xref.md](fb-xref.md) · [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |

### 挂起 · 壳面人话（唤醒：宿主主路径缺口清空后）

| ID | 域 | 要点 |
|----|------|------|
| G-UX-CPU-THIN | CPU | 【自有】中槽细条悬停人话；「转」不占条，回车仍跳。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |
| G-UX-ANN-HINT | ANN | 【自有】标签「复制名字」、最近跟跳「去掉最近」悬停去 G-LBL/G-RECENT。待你编译。加厚 [fb-bookmarks-labels.md](fb-bookmarks-labels.md) |
| G-UX-CPU-HINT | CPU | 【自有】「调试」菜单与反汇子项、寄存器改写、跟跳历史悬停人话，不写账本号。待你编译。加厚 [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md) |

### 挂起（2026-12-16 改口）

| ID | 要点 | 唤醒 |
|----|------|------|
| R-3801～3808 | 反汇行会话注释 | 跟跳历史可带走之后 |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。
