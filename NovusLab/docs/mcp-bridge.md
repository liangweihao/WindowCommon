# NovusLab MCP 桥（Wave A+B+C）

> 对齐 LessonSnap `127.0.0.1:52764` 形；Lab 独立端口 **52774**，不并进 `novus-lesson`。  
> MCP 脚本版本：`0.3.0-waveC` · 成帧：Cursor Agent Host = **NDJSON**；回复须同帧。

## 架构

```
Cursor Agent  ──stdio MCP──►  mcp/novuslab_mcp.py
                                   │
                                   │ TCP 一行命令 / 一行 JSON
                                   ▼
                            NovusLab.exe  McpBridge   ← 过渡：经 GUI
                            127.0.0.1:52774
                                   │
                                   ▼ GUI 线程
                     DebugBackendClient + ScanWorker + AddressTable
```

原则：本机回环、命令白名单、写操作要 `confirm=1` / `confirm=true`；**现况**调试/扫表 API 走 GUI 线程。

**终态（已拍板方向 · 未落地）**：MCP Adapter **直连 NovusCore**，与 Qt 皮并列客户端；皮可关、Agent 仍可用。见 [skin-core-multiclient.md](../../docs/arch/skin-core-multiclient.md) · 层包 G-CORE-SVC / G-MCP-CORE。

## Wave A 工具

| MCP tool | 桥命令 | 说明 |
|----------|--------|------|
| `nl_ping` | `ping` | 探活 |
| `nl_state` | `state` | CIP/CSP/regs/disasm/bps |
| `nl_ctrl` | `ctrl ACTION` | continue/pause/into/over/out；stop/detach 要 confirm |
| `nl_disasm` | `disasm [ADDR] [N]` | 反汇编 |
| `nl_mem_read` | `mem ADDR [SIZE]` | 读内存 hex |
| `nl_mem_write` | `memwrite ADDR HEX confirm=1` | 写内存（会话补丁） |
| `nl_bp_list` | `bplist` | 断点列表 |
| `nl_bp_set` | `bp ADDR confirm=1` | SoftBP |
| `nl_bp_clear` | `bc ADDR confirm=1` | 清一条 |
| `nl_goto` | `goto ADDR` | 视图跳转（不改 CIP） |

## Wave B 工具

| MCP tool | 桥命令 | 说明 |
|----------|--------|------|
| `nl_modules` | `modules` | 模块列表 |
| `nl_callstack` | `callstack` | 调用栈 + PC |
| `nl_dump` | `dump [ADDR] [SIZE]` | 可读 hex dump 文本 |
| `nl_memmap` | `map` | 内存映射 |
| `nl_notes` | `notes` | 会话备注列表 |
| `nl_note_set` | `note ADDR TEXT confirm=1` | 写/清备注（`clear=true`） |
| `nl_scan` | `scan exact\|next\|aob\|string\|status\|clear` | 扫内存；`string utf8\|utf16 [ci] TEXT`；同步等完成（≤120s） |
| `nl_table` | `table list\|add\|set\|freeze\|remove\|refresh` | 地址表；写要 confirm |

`scan` width：0=byte 1=word 2=dword 3=qword 4=float 5=double。

## Cursor 接线

`~/.cursor/mcp.json`（**UTF-8 无 BOM**）：

```json
{
  "mcpServers": {
    "novuslab": {
      "command": "E:\\code\\WindowCommon\\.tooling\\python312\\python.exe",
      "args": ["-u", "E:\\code\\WindowCommon\\NovusLab\\mcp\\novuslab_mcp.py"],
      "env": {
        "PYTHONUNBUFFERED": "1",
        "PYTHONIOENCODING": "utf-8"
      }
    }
  }
}
```

- 改 **Python**：重载 MCP  
- 改 **C++ 桥**：重编并重启 NovusLab  

MCP discovery 失败时：直连 TCP `52774`（`ping` / `state` / `modules`…）。

## 排障

| 现象 | 处理 |
|------|------|
| Cursor loading | 看 `%TEMP%\novuslab_mcp_debug.log`：要有 `frame=ndjson` + `wrote ndjson` |
| `bridge not listening` | 开 NovusLab；底栏「MCP：桥已开 …52774」 |
| `scan client not wired` | 旧 exe；重编 Wave B |
| 写被拒 | 缺 `confirm=true` |

## Wave C 工具

| MCP tool | 桥命令 | 说明 |
|----------|--------|------|
| `nl_xref` | `xref TARGET [scope] [match]` | 找引用 |
| `nl_analyze` | `analyze [ADDR]` | 模块函数表+xref 缓存 |
| `nl_pseudo` | `pseudo [ADDR]` | 伪代码草稿（CFG 抬升） |
| `nl_cfg` | `cfg [ADDR]` | CFG 文本 |
| `nl_eval` | `eval EXPR` | 条件表达式 1/0/-1 |
| `nl_bp_cond` | `bpcnd ADDR EXPR confirm=1` | 断点条件 |
| `nl_hwbp` | `hwbp ADDR [exec\|write\|access] [size] confirm=1` | 硬件断 |
| `nl_membp` | `membp BASE SIZE [kind] confirm=1` | 内存断 |
| `nl_patches` | `patches` | 会话补丁日志 |
| `nl_rollback` | `rollback INDEX\|addr ADDR confirm=1` | 回滚补丁 |
| `nl_assemble` | `assemble TEXT` | 迷你汇编预览（不写） |
| `nl_asm_write` | `asmwrite ADDR TEXT confirm=1` | 汇编写回 |

## 刻意不做

- 任意命令透传  
- SEH 工作台全套 UI 操作 / Graph 交互拖拽  
- 与 LessonSnap 共用端口  
