# M-THR · 线程 · TEB · 调用栈

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

TEB 字段、调用栈常驻、线程切换

## 附件 / FB 文档

- [fb-callstack.md](fb-callstack.md)

## 交叉引用

- M-CPU（PC 跳转）
- M-BP（线程相关断点）

## 已完成

| ID | 域 | 要点 | 
|----|----|------|
| W3-241 | TEB | LastError |
| W2-132 | TEB | TlsPtr |
| W2-133 | TEB | EnvPtr |
| W2-134 | TEB | StackBase |
| W2-135 | TEB | StackLimit |
| W3-245 | TEB | Self |
| W3-246 | TEB | ClientId |
| W2-138 | TEB | PEB* |
| W2-139 | TEB | 刷新按钮 |
| W2-140 | TEB | TID行 |
| W3-121 | STK | 常驻列表 |
| W3-122 | STK | 刷新按钮 |
| W3-123 | STK | 双击跳转 |
| W3-124 | STK | buildStackSlotRows |
| W3-125 | STK | 地址解析 |
| W4-235 | STK | 未调试 |
| W3-127 | STK | 随模块刷新 |
| W3-128 | STK | 导出需求 |
| W3-129 | STK | 复制需求 |
| W3-130 | STK | 与对话框对齐 |
| W3-242 | TEB | Tls |
| W3-243 | TEB | Env |
| W3-244 | TEB | Stack |
| W3-247 | TEB | PEB |
| W3-248 | TEB | 刷新 |
| W3-249 | TEB | TID |
| W3-250 | TEB | 回归 |
| W4-081 | CS | 常驻列表 |
| W4-082 | CS | 刷新 |
| W4-083 | CS | 双击PC跳转 |
| W4-084 | CS | buildCallStackFrames |
| W4-085 | CS | 未调试 |
| W4-086 | CS | 随模块刷新 |
| W4-087 | CS | 空帧 |
| W4-078 | CS | 与对话框对齐 |
| W4-079 | CS | 导出需求 |
| W4-080 | CS | 复制需求 |
| W4-241 | STK | 常驻 |
| W4-242 | STK | 刷新 |
| W4-233 | STK | 双击 |
| W4-234 | STK | 回归 |
| W4-236 | STK | 对齐 |
| W4-237 | STK | 导出 |
| W4-238 | STK | 复制 |
| W4-239 | STK | 空 |
| W4-240 | STK | 文档 |

### 已交付能力摘要（代码侧，待统一编译验证）

- 以 Wave2–4 落码与 FB 手测为准；细节见同目录 fb-*.md。

## 待办

| ID | 域 | 要点 | 
|----|----|------|
| W2-142 | TEB | TlsPtr |
| W2-143 | TEB | EnvPtr |
| R-202 | TEB | StackBase |
| R-203 | TEB | StackLimit |
| R-204 | TEB | Self |
| R-205 | TEB | ClientId |
| W2-148 | TEB | PEB* |
| W2-149 | TEB | 刷新按钮 |
| W2-150 | TEB | TID行 |
| W3-131 | STK | 常驻列表 |
| W3-132 | STK | 刷新按钮 |
| W3-133 | STK | 双击跳转 |
| W3-134 | STK | buildStackSlotRows |
| W3-135 | STK | 地址解析 |
| W4-255 | STK | 未调试 |
| W3-137 | STK | 随模块刷新 |
| W3-138 | STK | 导出需求 |
| W3-139 | STK | 复制需求 |
| W3-140 | STK | 与对话框对齐 |
| W3-261 | TEB | LastError |
| W3-262 | TEB | Tls |
| W3-263 | TEB | Env |
| W3-264 | TEB | Stack |
| W3-267 | TEB | PEB |
| W3-268 | TEB | 刷新 |
| W3-269 | TEB | TID |
| W3-270 | TEB | 回归 |
| W4-098 | CS | 与对话框对齐 |
| W4-099 | CS | 导出需求 |
| W4-100 | CS | 复制需求 |
| W4-091 | CS | 常驻列表 |
| W4-092 | CS | 刷新 |
| W4-093 | CS | 双击PC跳转 |
| W4-094 | CS | buildCallStackFrames |
| W4-095 | CS | 未调试 |
| W4-096 | CS | 随模块刷新 |
| W4-097 | CS | 空帧 |
| W4-253 | STK | 双击 |
| W4-254 | STK | 回归 |
| W4-256 | STK | 对齐 |
| W4-257 | STK | 导出 |
| W4-258 | STK | 复制 |
| W4-259 | STK | 空 |
| W4-260 | STK | 文档 |
| W4-251 | STK | 常驻 |
| W4-252 | STK | 刷新 |
| R-201 | TEB | TEB 基址 |
| R-206 | TEB | PEB 指针 |
| R-207 | TEB | 当前 TID |
| R-208 | TEB | 切换线程刷新 |
| R-209 | TEB | 导出 |
| R-210 | TEB | 复制 |

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。
