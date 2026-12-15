# M-HND · 句柄与特权

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

句柄类型真名、特权列表、TCP 枚举（N-15 子集）

## 附件 / FB 文档

- [fb-handles.md](fb-handles.md)

## 交叉引用

- 调试会话（进程句柄）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W2-021 | HND | 类型名映射 |
| W2-022 | HND | 汇总排序 |
| W2-023 | HND | 刷新按钮 |
| W2-024 | HND | 错误态 |
| W2-025 | HND | pid过滤 |
| W4-028 | HND | 导出需求 |
| W2-027 | HND | 复制需求 |
| W2-028 | HND | 高占用 |
| W3-187 | HND | 未知type# |
| W4-030 | HND | 对齐左栏 |
| W3-181 | HND | 静态名表 |
| W3-182 | HND | NtQueryObject需求 |
| W3-183 | HND | 缓存需求 |
| W4-036 | HND | 刷新 |
| W4-037 | HND | 排序 |
| W3-186 | HND | 导出 |
| W3-189 | HND | 权限 |
| W3-190 | HND | 召回 |
| W4-031 | HND | DuplicateHandle |
| W4-032 | HND | NtQueryObject |
| W4-033 | HND | TypeName |
| W4-034 | HND | 缓存样本句柄 |
| W4-035 | HND | 失败回落静态名 |
| W4-029 | HND | 权限不足提示 |
| W4-161 | PRIV | buildPrivilegeRows |
| W4-162 | PRIV | 常驻 |
| W4-153 | PRIV | 刷新 |
| W4-154 | PRIV | 失败提示 |
| W4-155 | PRIV | 未调试 |
| W4-156 | PRIV | 对齐 |
| W4-157 | PRIV | 导出需求 |
| W4-158 | PRIV | 复制需求 |
| W4-159 | PRIV | 高亮禁用 |
| W4-160 | PRIV | 文档 |
| W2-031 | HND | 类型名映射（去重并入） |
| W2-032 | HND | 汇总排序（去重并入） |
| W2-033 | HND | 刷新按钮（去重并入） |
| W2-034 | HND | 错误态（去重并入） |
| W2-035 | HND | pid过滤（去重并入） |
| W2-037 | HND | 复制需求（去重并入） |
| W2-038 | HND | 高占用（去重并入） |
| W3-201 | HND | 静态名表（去重并入） |
| W3-202 | HND | NtQueryObject需求（去重并入） |
| W3-203 | HND | 缓存需求（去重并入） |
| W3-207 | HND | 未知type#（去重并入） |
| W3-209 | HND | 权限（去重并入） |
| W3-210 | HND | 召回（去重并入） |
| W4-041 | HND | DuplicateHandle（去重并入） |
| W4-042 | HND | NtQueryObject（去重并入） |
| W4-043 | HND | TypeName（去重并入） |
| W4-044 | HND | 缓存样本句柄（去重并入） |
| W4-045 | HND | 失败回落静态名（去重并入） |
| W4-047 | HND | 排序（去重并入） |
| W4-048 | HND | 导出需求（去重并入） |
| W4-049 | HND | 权限不足提示（去重并入） |
| W4-050 | HND | 对齐左栏（去重并入） |
| W4-163 | PRIV | 刷新（去重并入） |
| W4-164 | PRIV | 失败提示（去重并入） |
| W4-165 | PRIV | 未调试（去重并入） |
| W4-166 | PRIV | 对齐（去重并入） |
| W4-167 | PRIV | 导出需求（去重并入） |
| W4-168 | PRIV | 复制需求（去重并入） |
| W4-169 | PRIV | 高亮禁用（去重并入） |
| W4-170 | PRIV | 文档（去重并入） |
| R-241 | HND | 句柄总数（matched/totalHandles） |
| R-242 | HND | 按类型汇总 |
| R-243 | HND | 类型名解析（静态+NtQueryObject） |
| R-244 | HND | 刷新 |
| R-245 | HND | 导出 |
| R-246 | HND | 复制 |
| R-247 | HND | 过滤 |
| R-248 | HND | 高占用告警（count≥100） |
| R-249 | HND | 与 PID 过滤 |
| R-250 | HND | 权限提示（ACCESS_DENIED 明文） |
| R-251 | TCP | 常驻面板（与句柄/特权同列） |
| R-252 | TCP | 枚举本进程连接（GetExtendedTcpTable IPv4 OWNER_PID） |
| R-253 | TCP | 行：本地/远端/状态名/PID |
| R-254 | TCP | 刷新按钮 |
| R-255 | TCP | 子串过滤 |
| R-256 | TCP | 复制面板 |
| R-257 | TCP | 导出 txt |
| R-258 | TCP | 失败/权限不足明文；未调试占位；0 条诚实空表 |
| R-711 | TCP | 本 PID TCP 含 IPv6 |
| R-712 | TCP | `[v4]`/`[v6]` 区分 |
| R-713 | TCP | 过滤对 v6 有效 |
| R-714 | TCP | 复制/导出含 v6 |
| R-715 | TCP | 无 v6 不假造 |
| R-716 | TCP | 权限/失败明文 |
| R-717 | TCP | 本刀不做完整句柄浏览器 |
| R-718 | TCP | 文档对照 [fb-handles.md](fb-handles.md) |
| R-801 | HND | 句柄汇总行双击 → 底栏/对话框出示该 type 说明（短） |
| R-802 | HND | 未知 type 诚实 type#N |
| R-803 | HND | 与过滤不打架 |
| R-804 | HND | 未调试占位 |
| R-805 | HND | 本刀不做完整句柄表浏览器 |
| R-806 | HND | 本刀不做跨进程树 |
| R-807 | HND | 高占用标红不回归 |
| R-808 | HND | 加厚 [fb-handles.md](fb-handles.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15：`setupHndPanels` 句柄/特权；TCP 本 PID **v4+v6**。细节见 [fb-handles.md](fb-handles.md)。  
- 2026-12-15 **编通待手测**：句柄类型双击说明 R-801～808。  
- 不做：完整句柄表浏览器、跨进程句柄树（后置）。

## 待办

（空）

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。

```mermaid
flowchart LR
  A[刷新句柄] --> B[按PID汇总]
  B --> C[过滤]
  C --> D[高占用标红]
  D --> E[复制/导出]
  F[刷新特权] --> G[ON绿/off灰]
  G --> H[复制/导出]
  I[刷新TCP] --> J[连接表]
  J --> K[过滤/复制/导出]
```
