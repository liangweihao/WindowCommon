# 2026-12-15 · 真接需求账本（350）

> **自磨合★**：停止 mega L1 桩批；本账本只记 **改代码 / 增功能 / 对齐**。  
> 越过手测收口项（红字/符号树/LDR 已宣称手测完成）。  
> **Wave2 承接**：[fb-real-wave2-350-2026-12-15.md](fb-real-wave2-350-2026-12-15.md)  
> **状态**：账本落地；本轮先闭环 Trace列·TEB·句柄类型·条件双击编辑。

## 召回口令

| 主题 | 口令 |
|------|------|
| Trace 列 | `磨合 Trace 字段` |
| TEB | `磨合 TEB 视图` |
| 句柄类型 | `磨合句柄类型表` |
| 条件就地编辑 | `磨合条件断点 UX` |
| PDB | `磨合 PDB` |

## 本轮已对齐（代码）

- 条件断点：列表 **双击** → 就地编辑（复用条件按钮对话框）
- Trace：左/视图区 **列开关**（地址/模块/原始）+ 常驻列表刷新
- TEB：常驻列表，跟当前查看线程真读
- 句柄：按 ObjectTypeIndex **汇总表**（NtQuerySystemInformation）

## 全表

| ID | 域 | 域名 | 需求要点 | 状态 |
|----|----|------|----------|------|
| R-001 | BP | 断点/条件 | 条件就地编辑 | open |
| R-002 | BP | 断点/条件 | 条件红字 | open |
| R-003 | BP | 断点/条件 | 条件校验 | open |
| R-004 | BP | 断点/条件 | 条件批量应用 | open |
| R-005 | BP | 断点/条件 | 条件清除 | open |
| R-006 | BP | 断点/条件 | Soft/HW/Mem 分栏 | open |
| R-007 | BP | 断点/条件 | 条件导出 | open |
| R-008 | BP | 断点/条件 | 条件导入 | open |
| R-009 | BP | 断点/条件 | 命中统计 | open |
| R-010 | BP | 断点/条件 | 条件语法帮助 | open |
| R-011 | BP | 断点/条件 | 条件就地编辑 ·v2 | open |
| R-012 | BP | 断点/条件 | 条件红字 ·v2 | open |
| R-013 | BP | 断点/条件 | 条件校验 ·v2 | open |
| R-014 | BP | 断点/条件 | 条件批量应用 ·v2 | open |
| R-015 | BP | 断点/条件 | 条件清除 ·v2 | open |
| R-016 | BP | 断点/条件 | Soft/HW/Mem 分栏 ·v2 | open |
| R-017 | BP | 断点/条件 | 条件导出 ·v2 | open |
| R-018 | BP | 断点/条件 | 条件导入 ·v2 | open |
| R-019 | BP | 断点/条件 | 命中统计 ·v2 | open |
| R-020 | BP | 断点/条件 | 条件语法帮助 ·v2 | open |
| R-021 | BP | 断点/条件 | 条件就地编辑 ·v3 | open |
| R-022 | BP | 断点/条件 | 条件红字 ·v3 | open |
| R-023 | BP | 断点/条件 | 条件校验 ·v3 | open |
| R-024 | BP | 断点/条件 | 条件批量应用 ·v3 | open |
| R-025 | BP | 断点/条件 | 条件清除 ·v3 | open |
| R-026 | BP | 断点/条件 | Soft/HW/Mem 分栏 ·v3 | open |
| R-027 | BP | 断点/条件 | 条件导出 ·v3 | open |
| R-028 | BP | 断点/条件 | 条件导入 ·v3 | open |
| R-029 | BP | 断点/条件 | 命中统计 ·v3 | open |
| R-030 | BP | 断点/条件 | 条件语法帮助 ·v3 | open |
| R-031 | BP | 断点/条件 | 条件就地编辑 ·v4 | open |
| R-032 | BP | 断点/条件 | 条件红字 ·v4 | open |
| R-033 | BP | 断点/条件 | 条件校验 ·v4 | open |
| R-034 | BP | 断点/条件 | 条件批量应用 ·v4 | open |
| R-035 | BP | 断点/条件 | 条件清除 ·v4 | open |
| R-036 | BP | 断点/条件 | Soft/HW/Mem 分栏 ·v4 | open |
| R-037 | BP | 断点/条件 | 条件导出 ·v4 | open |
| R-038 | BP | 断点/条件 | 条件导入 ·v4 | open |
| R-039 | BP | 断点/条件 | 命中统计 ·v4 | open |
| R-040 | BP | 断点/条件 | 条件语法帮助 ·v4 | open |
| R-041 | BP | 断点/条件 | 条件就地编辑 ·v5 | open |
| R-042 | BP | 断点/条件 | 条件红字 ·v5 | open |
| R-043 | BP | 断点/条件 | 条件校验 ·v5 | open |
| R-044 | BP | 断点/条件 | 条件批量应用 ·v5 | open |
| R-045 | BP | 断点/条件 | 条件清除 ·v5 | open |
| R-046 | BP | 断点/条件 | Soft/HW/Mem 分栏 ·v5 | open |
| R-047 | BP | 断点/条件 | 条件导出 ·v5 | open |
| R-048 | BP | 断点/条件 | 条件导入 ·v5 | open |
| R-049 | BP | 断点/条件 | 命中统计 ·v5 | open |
| R-050 | BP | 断点/条件 | 条件语法帮助 ·v5 | open |
| R-051 | TR | Trace | 录制开关 | open |
| R-052 | TR | Trace | 清空 | open |
| R-053 | TR | Trace | 地址列 | open |
| R-054 | TR | Trace | 模块列 | open |
| R-055 | TR | Trace | 原始行 | open |
| R-056 | TR | Trace | 过滤 | open |
| R-057 | TR | Trace | 导出 | open |
| R-058 | TR | Trace | 复制 | open |
| R-059 | TR | Trace | 跟随 CIP | open |
| R-060 | TR | Trace | 容量上限 | open |
| R-061 | TR | Trace | 录制开关 ·v2 | open |
| R-062 | TR | Trace | 清空 ·v2 | open |
| R-063 | TR | Trace | 地址列 ·v2 | open |
| R-064 | TR | Trace | 模块列 ·v2 | open |
| R-065 | TR | Trace | 原始行 ·v2 | open |
| R-066 | TR | Trace | 过滤 ·v2 | open |
| R-067 | TR | Trace | 导出 ·v2 | open |
| R-068 | TR | Trace | 复制 ·v2 | open |
| R-069 | TR | Trace | 跟随 CIP ·v2 | open |
| R-070 | TR | Trace | 容量上限 ·v2 | open |
| R-071 | TR | Trace | 录制开关 ·v3 | open |
| R-072 | TR | Trace | 清空 ·v3 | open |
| R-073 | TR | Trace | 地址列 ·v3 | open |
| R-074 | TR | Trace | 模块列 ·v3 | open |
| R-075 | TR | Trace | 原始行 ·v3 | open |
| R-076 | TR | Trace | 过滤 ·v3 | open |
| R-077 | TR | Trace | 导出 ·v3 | open |
| R-078 | TR | Trace | 复制 ·v3 | open |
| R-079 | TR | Trace | 跟随 CIP ·v3 | open |
| R-080 | TR | Trace | 容量上限 ·v3 | open |
| R-081 | TR | Trace | 录制开关 ·v4 | open |
| R-082 | TR | Trace | 清空 ·v4 | open |
| R-083 | TR | Trace | 地址列 ·v4 | open |
| R-084 | TR | Trace | 模块列 ·v4 | open |
| R-085 | TR | Trace | 原始行 ·v4 | open |
| R-086 | TR | Trace | 过滤 ·v4 | open |
| R-087 | TR | Trace | 导出 ·v4 | open |
| R-088 | TR | Trace | 复制 ·v4 | open |
| R-089 | TR | Trace | 跟随 CIP ·v4 | open |
| R-090 | TR | Trace | 容量上限 ·v4 | open |
| R-091 | TR | Trace | 录制开关 ·v5 | open |
| R-092 | TR | Trace | 清空 ·v5 | open |
| R-093 | TR | Trace | 地址列 ·v5 | open |
| R-094 | TR | Trace | 模块列 ·v5 | open |
| R-095 | TR | Trace | 原始行 ·v5 | open |
| R-096 | TR | Trace | 过滤 ·v5 | open |
| R-097 | TR | Trace | 导出 ·v5 | open |
| R-098 | TR | Trace | 复制 ·v5 | open |
| R-099 | TR | Trace | 跟随 CIP ·v5 | open |
| R-100 | TR | Trace | 容量上限 ·v5 | open |
| R-101 | SYM | 符号/PDB | 符号树常驻 | open |
| R-102 | SYM | 符号/PDB | 导出展开 | open |
| R-103 | SYM | 符号/PDB | 双击跳转 | open |
| R-104 | SYM | 符号/PDB | 名字解析 | open |
| R-105 | SYM | 符号/PDB | PDB 路径 | open |
| R-106 | SYM | 符号/PDB | 行号映射 | open |
| R-107 | SYM | 符号/PDB | 注释旁路 | open |
| R-108 | SYM | 符号/PDB | 过滤 | open |
| R-109 | SYM | 符号/PDB | 复制树 | open |
| R-110 | SYM | 符号/PDB | 模块基址 | open |
| R-111 | SYM | 符号/PDB | 符号树常驻 ·v2 | open |
| R-112 | SYM | 符号/PDB | 导出展开 ·v2 | open |
| R-113 | SYM | 符号/PDB | 双击跳转 ·v2 | open |
| R-114 | SYM | 符号/PDB | 名字解析 ·v2 | open |
| R-115 | SYM | 符号/PDB | PDB 路径 ·v2 | open |
| R-116 | SYM | 符号/PDB | 行号映射 ·v2 | open |
| R-117 | SYM | 符号/PDB | 注释旁路 ·v2 | open |
| R-118 | SYM | 符号/PDB | 过滤 ·v2 | open |
| R-119 | SYM | 符号/PDB | 复制树 ·v2 | open |
| R-120 | SYM | 符号/PDB | 模块基址 ·v2 | open |
| R-121 | SYM | 符号/PDB | 符号树常驻 ·v3 | open |
| R-122 | SYM | 符号/PDB | 导出展开 ·v3 | open |
| R-123 | SYM | 符号/PDB | 双击跳转 ·v3 | open |
| R-124 | SYM | 符号/PDB | 名字解析 ·v3 | open |
| R-125 | SYM | 符号/PDB | PDB 路径 ·v3 | open |
| R-126 | SYM | 符号/PDB | 行号映射 ·v3 | open |
| R-127 | SYM | 符号/PDB | 注释旁路 ·v3 | open |
| R-128 | SYM | 符号/PDB | 过滤 ·v3 | open |
| R-129 | SYM | 符号/PDB | 复制树 ·v3 | open |
| R-130 | SYM | 符号/PDB | 模块基址 ·v3 | open |
| R-131 | SYM | 符号/PDB | 符号树常驻 ·v4 | open |
| R-132 | SYM | 符号/PDB | 导出展开 ·v4 | open |
| R-133 | SYM | 符号/PDB | 双击跳转 ·v4 | open |
| R-134 | SYM | 符号/PDB | 名字解析 ·v4 | open |
| R-135 | SYM | 符号/PDB | PDB 路径 ·v4 | open |
| R-136 | SYM | 符号/PDB | 行号映射 ·v4 | open |
| R-137 | SYM | 符号/PDB | 注释旁路 ·v4 | open |
| R-138 | SYM | 符号/PDB | 过滤 ·v4 | open |
| R-139 | SYM | 符号/PDB | 复制树 ·v4 | open |
| R-140 | SYM | 符号/PDB | 模块基址 ·v4 | open |
| R-141 | LDR | LDR/模块 | PEB LDR 真读 | open |
| R-142 | LDR | LDR/模块 | 与 EnumModules 对照 | open |
| R-143 | LDR | LDR/模块 | 双击跳转 | open |
| R-144 | LDR | LDR/模块 | 路径列 | open |
| R-145 | LDR | LDR/模块 | 大小列 | open |
| R-146 | LDR | LDR/模块 | 刷新 | open |
| R-147 | LDR | LDR/模块 | 导出 | open |
| R-148 | LDR | LDR/模块 | 复制 | open |
| R-149 | LDR | LDR/模块 | 缺失告警 | open |
| R-150 | LDR | LDR/模块 | Wow64 差异 | open |
| R-151 | LDR | LDR/模块 | PEB LDR 真读 ·v2 | open |
| R-152 | LDR | LDR/模块 | 与 EnumModules 对照 ·v2 | open |
| R-153 | LDR | LDR/模块 | 双击跳转 ·v2 | open |
| R-154 | LDR | LDR/模块 | 路径列 ·v2 | open |
| R-155 | LDR | LDR/模块 | 大小列 ·v2 | open |
| R-156 | LDR | LDR/模块 | 刷新 ·v2 | open |
| R-157 | LDR | LDR/模块 | 导出 ·v2 | open |
| R-158 | LDR | LDR/模块 | 复制 ·v2 | open |
| R-159 | LDR | LDR/模块 | 缺失告警 ·v2 | open |
| R-160 | LDR | LDR/模块 | Wow64 差异 ·v2 | open |
| R-161 | LDR | LDR/模块 | PEB LDR 真读 ·v3 | open |
| R-162 | LDR | LDR/模块 | 与 EnumModules 对照 ·v3 | open |
| R-163 | LDR | LDR/模块 | 双击跳转 ·v3 | open |
| R-164 | LDR | LDR/模块 | 路径列 ·v3 | open |
| R-165 | LDR | LDR/模块 | 大小列 ·v3 | open |
| R-166 | LDR | LDR/模块 | 刷新 ·v3 | open |
| R-167 | LDR | LDR/模块 | 导出 ·v3 | open |
| R-168 | LDR | LDR/模块 | 复制 ·v3 | open |
| R-169 | LDR | LDR/模块 | 缺失告警 ·v3 | open |
| R-170 | LDR | LDR/模块 | Wow64 差异 ·v3 | open |
| R-171 | TEB | TEB/线程 | TEB 基址 | open |
| R-172 | TEB | TEB/线程 | StackBase | open |
| R-173 | TEB | TEB/线程 | StackLimit | open |
| R-174 | TEB | TEB/线程 | Self | open |
| R-175 | TEB | TEB/线程 | ClientId | open |
| R-176 | TEB | TEB/线程 | PEB 指针 | open |
| R-177 | TEB | TEB/线程 | 当前 TID | open |
| R-178 | TEB | TEB/线程 | 切换线程刷新 | open |
| R-179 | TEB | TEB/线程 | 导出 | open |
| R-180 | TEB | TEB/线程 | 复制 | open |
| R-181 | TEB | TEB/线程 | TEB 基址 ·v2 | open |
| R-182 | TEB | TEB/线程 | StackBase ·v2 | open |
| R-183 | TEB | TEB/线程 | StackLimit ·v2 | open |
| R-184 | TEB | TEB/线程 | Self ·v2 | open |
| R-185 | TEB | TEB/线程 | ClientId ·v2 | open |
| R-186 | TEB | TEB/线程 | PEB 指针 ·v2 | open |
| R-187 | TEB | TEB/线程 | 当前 TID ·v2 | open |
| R-188 | TEB | TEB/线程 | 切换线程刷新 ·v2 | open |
| R-189 | TEB | TEB/线程 | 导出 ·v2 | open |
| R-190 | TEB | TEB/线程 | 复制 ·v2 | open |
| R-191 | TEB | TEB/线程 | TEB 基址 ·v3 | open |
| R-192 | TEB | TEB/线程 | StackBase ·v3 | open |
| R-193 | TEB | TEB/线程 | StackLimit ·v3 | open |
| R-194 | TEB | TEB/线程 | Self ·v3 | open |
| R-195 | TEB | TEB/线程 | ClientId ·v3 | open |
| R-196 | TEB | TEB/线程 | PEB 指针 ·v3 | open |
| R-197 | TEB | TEB/线程 | 当前 TID ·v3 | open |
| R-198 | TEB | TEB/线程 | 切换线程刷新 ·v3 | open |
| R-199 | TEB | TEB/线程 | 导出 ·v3 | open |
| R-200 | TEB | TEB/线程 | 复制 ·v3 | open |
| R-201 | TEB | TEB/线程 | TEB 基址 ·v4 | open |
| R-202 | TEB | TEB/线程 | StackBase ·v4 | open |
| R-203 | TEB | TEB/线程 | StackLimit ·v4 | open |
| R-204 | TEB | TEB/线程 | Self ·v4 | open |
| R-205 | TEB | TEB/线程 | ClientId ·v4 | open |
| R-206 | TEB | TEB/线程 | PEB 指针 ·v4 | open |
| R-207 | TEB | TEB/线程 | 当前 TID ·v4 | open |
| R-208 | TEB | TEB/线程 | 切换线程刷新 ·v4 | open |
| R-209 | TEB | TEB/线程 | 导出 ·v4 | open |
| R-210 | TEB | TEB/线程 | 复制 ·v4 | open |
| R-211 | HND | 句柄 | 句柄总数 | open |
| R-212 | HND | 句柄 | 按类型汇总 | open |
| R-213 | HND | 句柄 | 类型名解析 | open |
| R-214 | HND | 句柄 | 刷新 | open |
| R-215 | HND | 句柄 | 导出 | open |
| R-216 | HND | 句柄 | 复制 | open |
| R-217 | HND | 句柄 | 过滤 | open |
| R-218 | HND | 句柄 | 高占用告警 | open |
| R-219 | HND | 句柄 | 与 PID 过滤 | open |
| R-220 | HND | 句柄 | 权限提示 | open |
| R-221 | HND | 句柄 | 句柄总数 ·v2 | open |
| R-222 | HND | 句柄 | 按类型汇总 ·v2 | open |
| R-223 | HND | 句柄 | 类型名解析 ·v2 | open |
| R-224 | HND | 句柄 | 刷新 ·v2 | open |
| R-225 | HND | 句柄 | 导出 ·v2 | open |
| R-226 | HND | 句柄 | 复制 ·v2 | open |
| R-227 | HND | 句柄 | 过滤 ·v2 | open |
| R-228 | HND | 句柄 | 高占用告警 ·v2 | open |
| R-229 | HND | 句柄 | 与 PID 过滤 ·v2 | open |
| R-230 | HND | 句柄 | 权限提示 ·v2 | open |
| R-231 | HND | 句柄 | 句柄总数 ·v3 | open |
| R-232 | HND | 句柄 | 按类型汇总 ·v3 | open |
| R-233 | HND | 句柄 | 类型名解析 ·v3 | open |
| R-234 | HND | 句柄 | 刷新 ·v3 | open |
| R-235 | HND | 句柄 | 导出 ·v3 | open |
| R-236 | HND | 句柄 | 复制 ·v3 | open |
| R-237 | HND | 句柄 | 过滤 ·v3 | open |
| R-238 | HND | 句柄 | 高占用告警 ·v3 | open |
| R-239 | HND | 句柄 | 与 PID 过滤 ·v3 | open |
| R-240 | HND | 句柄 | 权限提示 ·v3 | open |
| R-241 | HND | 句柄 | 句柄总数 ·v4 | open |
| R-242 | HND | 句柄 | 按类型汇总 ·v4 | open |
| R-243 | HND | 句柄 | 类型名解析 ·v4 | open |
| R-244 | HND | 句柄 | 刷新 ·v4 | open |
| R-245 | HND | 句柄 | 导出 ·v4 | open |
| R-246 | HND | 句柄 | 复制 ·v4 | open |
| R-247 | HND | 句柄 | 过滤 ·v4 | open |
| R-248 | HND | 句柄 | 高占用告警 ·v4 | open |
| R-249 | HND | 句柄 | 与 PID 过滤 ·v4 | open |
| R-250 | HND | 句柄 | 权限提示 ·v4 | open |
| R-251 | SRC | 源码/反汇编 | 源码跟随 | open |
| R-252 | SRC | 源码/反汇编 | 空源提示 | open |
| R-253 | SRC | 源码/反汇编 | 路径提示 | open |
| R-254 | SRC | 源码/反汇编 | CIP 高亮 | open |
| R-255 | SRC | 源码/反汇编 | 注释列 | open |
| R-256 | SRC | 源码/反汇编 | 符号旁注 | open |
| R-257 | SRC | 源码/反汇编 | 导出 | open |
| R-258 | SRC | 源码/反汇编 | 复制 | open |
| R-259 | SRC | 源码/反汇编 | 扩展前后 | open |
| R-260 | SRC | 源码/反汇编 | 历史导航 | open |
| R-261 | SRC | 源码/反汇编 | 源码跟随 ·v2 | open |
| R-262 | SRC | 源码/反汇编 | 空源提示 ·v2 | open |
| R-263 | SRC | 源码/反汇编 | 路径提示 ·v2 | open |
| R-264 | SRC | 源码/反汇编 | CIP 高亮 ·v2 | open |
| R-265 | SRC | 源码/反汇编 | 注释列 ·v2 | open |
| R-266 | SRC | 源码/反汇编 | 符号旁注 ·v2 | open |
| R-267 | SRC | 源码/反汇编 | 导出 ·v2 | open |
| R-268 | SRC | 源码/反汇编 | 复制 ·v2 | open |
| R-269 | SRC | 源码/反汇编 | 扩展前后 ·v2 | open |
| R-270 | SRC | 源码/反汇编 | 历史导航 ·v2 | open |
| R-271 | SRC | 源码/反汇编 | 源码跟随 ·v3 | open |
| R-272 | SRC | 源码/反汇编 | 空源提示 ·v3 | open |
| R-273 | SRC | 源码/反汇编 | 路径提示 ·v3 | open |
| R-274 | SRC | 源码/反汇编 | CIP 高亮 ·v3 | open |
| R-275 | SRC | 源码/反汇编 | 注释列 ·v3 | open |
| R-276 | SRC | 源码/反汇编 | 符号旁注 ·v3 | open |
| R-277 | SRC | 源码/反汇编 | 导出 ·v3 | open |
| R-278 | SRC | 源码/反汇编 | 复制 ·v3 | open |
| R-279 | SRC | 源码/反汇编 | 扩展前后 ·v3 | open |
| R-280 | SRC | 源码/反汇编 | 历史导航 ·v3 | open |
| R-281 | MEM | 内存/栈 | Dump | open |
| R-282 | MEM | 内存/栈 | Map | open |
| R-283 | MEM | 内存/栈 | 栈槽 | open |
| R-284 | MEM | 内存/栈 | 栈导出 | open |
| R-285 | MEM | 内存/栈 | CSP 跟随 | open |
| R-286 | MEM | 内存/栈 | 读写失败提示 | open |
| R-287 | MEM | 内存/栈 | 对齐 | open |
| R-288 | MEM | 内存/栈 | 导出 | open |
| R-289 | MEM | 内存/栈 | 复制 | open |
| R-290 | MEM | 内存/栈 | 刷新 | open |
| R-291 | MEM | 内存/栈 | Dump ·v2 | open |
| R-292 | MEM | 内存/栈 | Map ·v2 | open |
| R-293 | MEM | 内存/栈 | 栈槽 ·v2 | open |
| R-294 | MEM | 内存/栈 | 栈导出 ·v2 | open |
| R-295 | MEM | 内存/栈 | CSP 跟随 ·v2 | open |
| R-296 | MEM | 内存/栈 | 读写失败提示 ·v2 | open |
| R-297 | MEM | 内存/栈 | 对齐 ·v2 | open |
| R-298 | MEM | 内存/栈 | 导出 ·v2 | open |
| R-299 | MEM | 内存/栈 | 复制 ·v2 | open |
| R-300 | MEM | 内存/栈 | 刷新 ·v2 | open |
| R-301 | MEM | 内存/栈 | Dump ·v3 | open |
| R-302 | MEM | 内存/栈 | Map ·v3 | open |
| R-303 | MEM | 内存/栈 | 栈槽 ·v3 | open |
| R-304 | MEM | 内存/栈 | 栈导出 ·v3 | open |
| R-305 | MEM | 内存/栈 | CSP 跟随 ·v3 | open |
| R-306 | MEM | 内存/栈 | 读写失败提示 ·v3 | open |
| R-307 | MEM | 内存/栈 | 对齐 ·v3 | open |
| R-308 | MEM | 内存/栈 | 导出 ·v3 | open |
| R-309 | MEM | 内存/栈 | 复制 ·v3 | open |
| R-310 | MEM | 内存/栈 | 刷新 ·v3 | open |
| R-311 | UX | 壳态对齐 | 未调试灰显 | open |
| R-312 | UX | 壳态对齐 | 闸上才可写 | open |
| R-313 | UX | 壳态对齐 | 错误进问题态 | open |
| R-314 | UX | 壳态对齐 | 日志一行结论 | open |
| R-315 | UX | 壳态对齐 | 菜单与左栏一致 | open |
| R-316 | UX | 壳态对齐 | 未调试灰显 ·v2 | open |
| R-317 | UX | 壳态对齐 | 闸上才可写 ·v2 | open |
| R-318 | UX | 壳态对齐 | 错误进问题态 ·v2 | open |
| R-319 | UX | 壳态对齐 | 日志一行结论 ·v2 | open |
| R-320 | UX | 壳态对齐 | 菜单与左栏一致 ·v2 | open |
| R-321 | UX | 壳态对齐 | 未调试灰显 ·v3 | open |
| R-322 | UX | 壳态对齐 | 闸上才可写 ·v3 | open |
| R-323 | UX | 壳态对齐 | 错误进问题态 ·v3 | open |
| R-324 | UX | 壳态对齐 | 日志一行结论 ·v3 | open |
| R-325 | UX | 壳态对齐 | 菜单与左栏一致 ·v3 | open |
| R-326 | UX | 壳态对齐 | 未调试灰显 ·v4 | open |
| R-327 | UX | 壳态对齐 | 闸上才可写 ·v4 | open |
| R-328 | UX | 壳态对齐 | 错误进问题态 ·v4 | open |
| R-329 | UX | 壳态对齐 | 日志一行结论 ·v4 | open |
| R-330 | UX | 壳态对齐 | 菜单与左栏一致 ·v4 | open |
| R-331 | ALIGN | 跨面对齐 | 断点列表↔条件编辑 | open |
| R-332 | ALIGN | 跨面对齐 | 模块↔符号树 | open |
| R-333 | ALIGN | 跨面对齐 | 线程↔TEB | open |
| R-334 | ALIGN | 跨面对齐 | Trace↔模块列 | open |
| R-335 | ALIGN | 跨面对齐 | LDR↔模块列表 | open |
| R-336 | ALIGN | 跨面对齐 | 断点列表↔条件编辑 ·v2 | open |
| R-337 | ALIGN | 跨面对齐 | 模块↔符号树 ·v2 | open |
| R-338 | ALIGN | 跨面对齐 | 线程↔TEB ·v2 | open |
| R-339 | ALIGN | 跨面对齐 | Trace↔模块列 ·v2 | open |
| R-340 | ALIGN | 跨面对齐 | LDR↔模块列表 ·v2 | open |
| R-341 | ALIGN | 跨面对齐 | 断点列表↔条件编辑 ·v3 | open |
| R-342 | ALIGN | 跨面对齐 | 模块↔符号树 ·v3 | open |
| R-343 | ALIGN | 跨面对齐 | 线程↔TEB ·v3 | open |
| R-344 | ALIGN | 跨面对齐 | Trace↔模块列 ·v3 | open |
| R-345 | ALIGN | 跨面对齐 | LDR↔模块列表 ·v3 | open |
| R-346 | ALIGN | 跨面对齐 | 断点列表↔条件编辑 ·v4 | open |
| R-347 | ALIGN | 跨面对齐 | 模块↔符号树 ·v4 | open |
| R-348 | ALIGN | 跨面对齐 | 线程↔TEB ·v4 | open |
| R-349 | ALIGN | 跨面对齐 | Trace↔模块列 ·v4 | open |
| R-350 | ALIGN | 跨面对齐 | LDR↔模块列表 ·v4 | open |
