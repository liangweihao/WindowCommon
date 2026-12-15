# FB-CPU · 内置汇编写回（N-03 子集）

> **功能块**。宿主：【NovusDbg】CPU 内置汇编。  
> **状态**：码落地 · **编通/手测待用户通知**（2026-12-15 · R-351～R-358）。  
> **不做**：完整 XED/asmjit 全指令集、多行块、`{$}` 脚本。

## 对照

| 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|----------|
| 【NovusDbg】内置汇编 / Assembler | Feature-set N-03；迷你助记符表 + hex | **复刻子集** | 全指令集编码、相对跳转表达式、多行块、AA `{$}` |

## 改后主路径

```mermaid
flowchart LR
  A[闸停] --> B[反汇行 / 工具「汇编」]
  B --> C[输入助记符或 hex]
  C --> D[预览编码 + 槽长]
  D --> E{确认}
  E -->|是| F[writeMemoryBytes]
  F --> G[刷新反汇 + 结论日志]
  E -->|否| H[取消]
```

## 完成定义（手测 · 待跑）

1. 运行中写入口灰/拒：须闸停。  
2. 选反汇行 →「汇编…」→ 输入 `nop` → 预览可见 → 确认后该址变 `nop`（短槽填 NOP）。  
3. 超长编码拒写并明文。  
4. 写后反汇跟该址；底栏「结论：」一行。  
5. 不可写页：明文「页不可写/权限不足」。

## 代码落点

| 层 | 路径 |
|----|------|
| 编码/槽 | `DebugBackendClient::assembleMini` / `prepareAssemblePatch` |
| 行槽 | `DebugModePage::currentDisasmInsnSpan` |
| 写 | `writeMemoryBytes`（ACCESS_DENIED 明文） |
| UI | `assembleAtRequested`；视图菜单「汇编当前行…」；反汇右键「汇编…」；工具 `assemble` |

## 校准

| 日 | 内容 |
|----|------|
| 2026-12-15 | R-351～R-358 码落地；预览确认 + NOP 填槽 + 超长拒；编通待通知 |
