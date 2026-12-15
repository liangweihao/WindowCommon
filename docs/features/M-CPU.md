# M-CPU · 反汇编与导航

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

FB-CPU、指令旁注、CIP/跳转、栈槽跟跳入口

## 附件 / FB 文档

- [fb-cpu-virtual-disasm.md](fb-cpu-virtual-disasm.md)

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

### 已交付能力摘要（代码侧，待统一编译验证）

- 以 Wave2–4 落码与 FB 手测为准；细节见同目录 fb-*.md。

## 待办

| ID | 域 | 要点 | 
|----|----|------|
| W2-079 | ASM | 性能上限 |
| W2-080 | ASM | 对齐 CIP |
| W4-192 | ASM | 模块旁注 |
| W2-072 | ASM | call目标旁注 |
| W2-073 | ASM | jmp目标旁注 |
| W2-074 | ASM | 跳过分号行 |
| W2-075 | ASM | 去重旁注 |
| W2-076 | ASM | 中文注释分隔 |
| W2-077 | ASM | 跟 disasmWindow |
| W2-078 | ASM | 跟 applyDisasm |
| W3-171 | ASM | SymFromAddr |
| W3-173 | ASM | 符号旁注 |
| W3-174 | ASM | call目标 |
| W3-175 | ASM | jmp目标 |
| W3-176 | ASM | 去重 |
| W3-177 | ASM | 分号跳过 |
| W4-198 | ASM | ensureSym |
| W4-194 | ASM | 性能 |
| W3-180 | ASM | 对齐disasmWindow |
| W4-193 | ASM | 回归 |
| W4-195 | ASM | 分号 |
| W4-196 | ASM | call |
| W4-197 | ASM | jmp |
| W4-199 | ASM | PDB路径 |
| W4-200 | ASM | 文档 |
| W4-191 | ASM | Sym旁注 |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。
