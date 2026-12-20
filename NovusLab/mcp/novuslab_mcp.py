"""stdio MCP server for NovusLab. Talks to NovusLab bridge on 127.0.0.1:52774.

Cursor Agent Host speaks NDJSON (one JSON object per line).
Classic MCP / our smoke tests speak Content-Length headers.
We mirror whichever framing the client used on the first request.
"""

import json
import os
import socket
import sys
import time
import traceback

HOST = "127.0.0.1"
PORT = 52774
DEBUG_LOG = os.path.join(os.environ.get("TEMP", "."), "novuslab_mcp_debug.log")

# "ndjson" | "clen" — set on first successful read
_FRAME = None

SLOW = {
    "state",
    "disasm",
    "mem",
    "memwrite",
    "bp",
    "bc",
    "bplist",
    "goto",
    "ctrl",
    "modules",
    "callstack",
    "stack",
    "dump",
    "map",
    "notes",
    "note",
    "scan",
    "table",
    "xref",
    "analyze",
    "pseudo",
    "pseudocode",
    "cfg",
    "eval",
    "bpcnd",
    "hwbp",
    "membp",
    "patches",
    "rollback",
    "assemble",
    "asmwrite",
}


def dbg(msg):
    try:
        with open(DEBUG_LOG, "a", encoding="utf-8") as f:
            f.write(f"{time.strftime('%H:%M:%S')} {msg}\n")
    except Exception:
        pass


def read_message():
    """Read one JSON-RPC message; remember client framing."""
    global _FRAME
    first = sys.stdin.buffer.readline()
    if not first:
        dbg("stdin EOF")
        return None

    stripped = first.lstrip()
    if stripped.startswith(b"{"):
        _FRAME = "ndjson"
        dbg(f"ndjson line len={len(first)}")
        return json.loads(first.decode("utf-8"))

    # Content-Length headers
    _FRAME = "clen"
    headers = {}
    line = first
    while True:
        if line in (b"\r\n", b"\n"):
            break
        try:
            key, value = line.decode("ascii", errors="replace").split(":", 1)
        except ValueError:
            dbg(f"bad header line={line[:80]!r}")
            return None
        headers[key.strip().lower()] = value.strip()
        line = sys.stdin.buffer.readline()
        if not line:
            dbg("EOF mid-headers")
            return None

    length = int(headers.get("content-length", "0") or "0")
    if length <= 0:
        dbg(f"no content-length headers={headers}")
        return None
    body = sys.stdin.buffer.read(length)
    dbg(f"clen={length} body_len={len(body)}")
    return json.loads(body.decode("utf-8"))


def write_message(payload):
    body = json.dumps(payload, ensure_ascii=True, separators=(",", ":")).encode("utf-8")
    if _FRAME == "ndjson":
        # Cursor Agent Host: one JSON line, no Content-Length
        sys.stdout.buffer.write(body + b"\n")
        sys.stdout.buffer.flush()
        dbg(f"wrote ndjson {len(body)} bytes")
    else:
        sys.stdout.buffer.write(f"Content-Length: {len(body)}\r\n\r\n".encode("ascii"))
        sys.stdout.buffer.write(body)
        sys.stdout.buffer.flush()
        dbg(f"wrote clen {len(body)} bytes")


def query_bridge(line):
    payload = (line + "\n").encode("utf-8")
    head = line.split(" ", 1)[0].lower()
    timeout = 30 if head in SLOW else 5
    try:
        with socket.create_connection((HOST, PORT), timeout=timeout) as sock:
            sock.settimeout(timeout)
            sock.sendall(payload)
            data = b""
            while b"\n" not in data:
                chunk = sock.recv(8192)
                if not chunk:
                    break
                data += chunk
    except OSError as exc:
        return json.dumps(
            {
                "ok": False,
                "error": f"NovusLab MCP bridge not listening: {exc}",
                "hint": "Start NovusLab.exe (Wave A bridge on 127.0.0.1:52774).",
                "port": PORT,
            },
            ensure_ascii=True,
        )
    text = data.decode("utf-8", errors="replace").strip()
    return text or '{"ok":false,"error":"empty reply"}'


def tool_result(text):
    return {"content": [{"type": "text", "text": text}]}


def require_confirm(args):
    v = args.get("confirm")
    if v is True or v == 1 or v == "1":
        return True
    if isinstance(v, str) and v.strip().lower() in {"true", "yes", "y"}:
        return True
    return False


def tools_list():
    return [
        {
            "name": "nl_state",
            "description": "NovusLab Wave A: read debug state (cip/csp/regs/disasm/bps). Prefer this before ctrl. If MCP discovery fails, TCP 127.0.0.1:52774 state.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_ctrl",
            "description": "Control debuggee. action: continue|pause|into|over|out|detach|stop. stop/detach require confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "action": {"type": "string"},
                    "confirm": {
                        "type": "boolean",
                        "description": "Required true for stop/detach.",
                    },
                },
                "required": ["action"],
            },
        },
        {
            "name": "nl_disasm",
            "description": "Disassemble at addr (hex string) for count instructions (default 16).",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string", "description": "Hex address; omit = CIP"},
                    "count": {"type": "integer"},
                },
            },
        },
        {
            "name": "nl_mem_read",
            "description": "Read memory bytes. Returns hex. size default 64, max 4096.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "size": {"type": "integer"},
                },
                "required": ["addr"],
            },
        },
        {
            "name": "nl_mem_write",
            "description": "Write memory (session patch). Requires confirm=true. hex is contiguous hex digits.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "hex": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "hex", "confirm"],
            },
        },
        {
            "name": "nl_bp_list",
            "description": "List Soft/HW/Mem user breakpoints.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_bp_set",
            "description": "Set SoftBP at addr. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "confirm"],
            },
        },
        {
            "name": "nl_bp_clear",
            "description": "Clear breakpoint at addr. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "confirm"],
            },
        },
        {
            "name": "nl_goto",
            "description": "View-disasm jump (does not change CIP). Push recent goto.",
            "inputSchema": {
                "type": "object",
                "properties": {"addr": {"type": "string"}},
                "required": ["addr"],
            },
        },
        {
            "name": "nl_ping",
            "description": "Ping NovusLab MCP bridge.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        # ── Wave B ──────────────────────────────────────────────
        {
            "name": "nl_modules",
            "description": "Wave B: list loaded modules (debug session).",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_callstack",
            "description": "Wave B: call stack frames + PCs.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_dump",
            "description": "Wave B: hex dump text at addr (default CIP). size default 256.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "size": {"type": "integer"},
                },
            },
        },
        {
            "name": "nl_memmap",
            "description": "Wave B: VirtualQueryEx memory map rows.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_notes",
            "description": "Wave B: list session notes.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_note_set",
            "description": "Wave B: set/clear session note. clear=true clears. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "text": {"type": "string"},
                    "clear": {"type": "boolean"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "confirm"],
            },
        },
        {
            "name": "nl_scan",
            "description": "Wave B: memory scan. action=exact|next|aob|status|hits|clear. width 0=byte..5=double (default 2=dword). clear needs confirm. exact/next/aob wait up to 120s.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "action": {"type": "string"},
                    "value": {"type": "string"},
                    "width": {"type": "integer"},
                    "mode": {"type": "integer"},
                    "pattern": {"type": "string"},
                    "module": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["action"],
            },
        },
        {
            "name": "nl_table",
            "description": "Wave B: address table. action=list|add|set|freeze|remove|refresh. writes need confirm.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "action": {"type": "string"},
                    "addr": {"type": "string"},
                    "value": {"type": "string"},
                    "size": {"type": "integer"},
                    "index": {"type": "integer"},
                    "frozen": {"type": "boolean"},
                    "confirm": {"type": "boolean"},
                },
            },
        },
        # ── Wave C ──────────────────────────────────────────────
        {
            "name": "nl_xref",
            "description": "Wave C: find xrefs to target. scopeKind 0=module..6=function; matchMode 0=code 1=data 2=str 3=ptr.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "scope": {"type": "integer"},
                    "match": {"type": "integer"},
                },
                "required": ["addr"],
            },
        },
        {
            "name": "nl_analyze",
            "description": "Wave C: analyze module functions + xref cache at tip (default CIP).",
            "inputSchema": {
                "type": "object",
                "properties": {"addr": {"type": "string"}},
            },
        },
        {
            "name": "nl_pseudo",
            "description": "Pseudocode: prefer Ghidra live-memory decompile (header decompiler:ghidra); fallback CFG C++ lift. addr optional=CIP.",
            "inputSchema": {
                "type": "object",
                "properties": {"addr": {"type": "string"}},
            },
        },
        {
            "name": "nl_cfg",
            "description": "Wave C: function CFG text at addr/CIP.",
            "inputSchema": {
                "type": "object",
                "properties": {"addr": {"type": "string"}},
            },
        },
        {
            "name": "nl_eval",
            "description": "Wave C: evaluate break-condition expression (1/0/-1).",
            "inputSchema": {
                "type": "object",
                "properties": {"expr": {"type": "string"}},
                "required": ["expr"],
            },
        },
        {
            "name": "nl_bp_cond",
            "description": "Wave C: set Soft/HW/Mem break condition. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "expr": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "expr", "confirm"],
            },
        },
        {
            "name": "nl_hwbp",
            "description": "Wave C: hardware BP. kind=exec|write|access. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "kind": {"type": "string"},
                    "size": {"type": "integer"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "confirm"],
            },
        },
        {
            "name": "nl_membp",
            "description": "Wave C: memory BP. kind=write|read|execute. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "size": {"type": "integer"},
                    "kind": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "size", "confirm"],
            },
        },
        {
            "name": "nl_patches",
            "description": "Wave C: session patch log rows.",
            "inputSchema": {"type": "object", "properties": {}},
        },
        {
            "name": "nl_rollback",
            "description": "Wave C: rollback patch by index or addr. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "index": {"type": "integer"},
                    "addr": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["confirm"],
            },
        },
        {
            "name": "nl_assemble",
            "description": "Wave C: mini assemble preview (nop/ret/…). Returns hex; does not write.",
            "inputSchema": {
                "type": "object",
                "properties": {"text": {"type": "string"}},
                "required": ["text"],
            },
        },
        {
            "name": "nl_asm_write",
            "description": "Wave C: assembleMini + session patch write. Requires confirm=true.",
            "inputSchema": {
                "type": "object",
                "properties": {
                    "addr": {"type": "string"},
                    "text": {"type": "string"},
                    "confirm": {"type": "boolean"},
                },
                "required": ["addr", "text", "confirm"],
            },
        },
    ]


def handle_tool(name, args):
    args = args or {}
    if name == "nl_ping":
        return query_bridge("ping")
    if name == "nl_state":
        return query_bridge("state")
    if name == "nl_bp_list":
        return query_bridge("bplist")
    if name == "nl_mem_read":
        addr = str(args.get("addr") or "").strip()
        size = int(args.get("size") or 64)
        return query_bridge(f"mem {addr} {size}")
    if name == "nl_mem_write":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required for nl_mem_write"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        hx = str(args.get("hex") or "").strip()
        return query_bridge(f"memwrite {addr} {hx} confirm=1")
    if name == "nl_bp_set":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required for nl_bp_set"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        return query_bridge(f"bp {addr} confirm=1")
    if name == "nl_bp_clear":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required for nl_bp_clear"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        return query_bridge(f"bc {addr} confirm=1")
    if name == "nl_goto":
        addr = str(args.get("addr") or "").strip()
        return query_bridge(f"goto {addr}")
    if name == "nl_ctrl":
        action = str(args.get("action") or "").strip().lower()
        if not action:
            return json.dumps({"ok": False, "error": "action required"}, ensure_ascii=True)
        if action in {"stop", "detach"} and not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": f"confirm=true required for ctrl {action}"},
                ensure_ascii=True,
            )
        if action in {"stop", "detach"}:
            return query_bridge(f"ctrl {action} confirm=1")
        return query_bridge(f"ctrl {action}")
    # Wave B
    if name == "nl_modules":
        return query_bridge("modules")
    if name == "nl_callstack":
        return query_bridge("callstack")
    if name == "nl_dump":
        addr = str(args.get("addr") or "").strip()
        size = int(args.get("size") or 256)
        if addr:
            return query_bridge(f"dump {addr} {size}")
        if size != 256:
            st = query_bridge("state")
            try:
                cip = json.loads(st).get("cip") or "0"
            except Exception:
                return st
            return query_bridge(f"dump {cip} {size}")
        return query_bridge("dump")
    if name == "nl_memmap":
        return query_bridge("map")
    if name == "nl_notes":
        return query_bridge("notes")
    if name == "nl_note_set":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required for nl_note_set"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        if args.get("clear") is True:
            return query_bridge(f"note clear {addr} confirm=1")
        text = " ".join(str(args.get("text") or "").split())
        return query_bridge(f"note {addr} {text} confirm=1")
    if name == "nl_scan":
        action = str(args.get("action") or "").strip().lower()
        if action in {"status", "hits"}:
            return query_bridge("scan status")
        if action == "clear":
            if not require_confirm(args):
                return json.dumps(
                    {"ok": False, "error": "confirm=true required for scan clear"},
                    ensure_ascii=True,
                )
            return query_bridge("scan clear confirm=1")
        if action == "exact":
            value = str(args.get("value") or "").strip()
            width = int(args.get("width") if args.get("width") is not None else 2)
            mode = int(args.get("mode") if args.get("mode") is not None else 0)
            return query_bridge(f"scan exact {value} {width} {mode}")
        if action == "next":
            value = str(args.get("value") or "").strip()
            width = args.get("width")
            mode = int(args.get("mode") if args.get("mode") is not None else 0)
            if width is None:
                return query_bridge(f"scan next {value}")
            return query_bridge(f"scan next {value} {int(width)} {mode}")
        if action == "aob":
            pattern = str(args.get("pattern") or "").strip()
            module = str(args.get("module") or "").strip()
            if module:
                return query_bridge(f"scan aob {pattern} {module}")
            return query_bridge(f"scan aob {pattern}")
        return json.dumps(
            {"ok": False, "error": f"unknown scan action {action}"},
            ensure_ascii=True,
        )
    if name == "nl_table":
        action = str(args.get("action") or "list").strip().lower()
        if action in {"list", ""}:
            return query_bridge("table list")
        if action == "refresh":
            return query_bridge("table refresh")
        if action == "add":
            if not require_confirm(args):
                return json.dumps(
                    {"ok": False, "error": "confirm=true required"},
                    ensure_ascii=True,
                )
            addr = str(args.get("addr") or "").strip()
            value = str(args.get("value") or "0").strip()
            size = int(args.get("size") or 4)
            return query_bridge(f"table add {addr} {value} {size} confirm=1")
        if action == "set":
            if not require_confirm(args):
                return json.dumps(
                    {"ok": False, "error": "confirm=true required"},
                    ensure_ascii=True,
                )
            index = int(args.get("index"))
            value = str(args.get("value") or "").strip()
            return query_bridge(f"table set {index} {value} confirm=1")
        if action == "freeze":
            if not require_confirm(args):
                return json.dumps(
                    {"ok": False, "error": "confirm=true required"},
                    ensure_ascii=True,
                )
            index = int(args.get("index"))
            frozen = 1 if args.get("frozen", True) else 0
            return query_bridge(f"table freeze {index} {frozen} confirm=1")
        if action in {"remove", "del"}:
            if not require_confirm(args):
                return json.dumps(
                    {"ok": False, "error": "confirm=true required"},
                    ensure_ascii=True,
                )
            index = int(args.get("index"))
            return query_bridge(f"table remove {index} confirm=1")
        return json.dumps(
            {"ok": False, "error": f"unknown table action {action}"},
            ensure_ascii=True,
        )
    # Wave C
    if name == "nl_xref":
        addr = str(args.get("addr") or "").strip()
        scope = int(args.get("scope") if args.get("scope") is not None else 0)
        match = int(args.get("match") if args.get("match") is not None else 0)
        return query_bridge(f"xref {addr} {scope} {match}")
    if name == "nl_analyze":
        addr = str(args.get("addr") or "").strip()
        return query_bridge(f"analyze {addr}" if addr else "analyze")
    if name == "nl_pseudo":
        addr = str(args.get("addr") or "").strip()
        return query_bridge(f"pseudo {addr}" if addr else "pseudo")
    if name == "nl_cfg":
        addr = str(args.get("addr") or "").strip()
        return query_bridge(f"cfg {addr}" if addr else "cfg")
    if name == "nl_eval":
        expr = str(args.get("expr") or "").strip()
        return query_bridge(f"eval {expr}")
    if name == "nl_bp_cond":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        expr = str(args.get("expr") or "").strip()
        return query_bridge(f"bpcnd {addr} {expr} confirm=1")
    if name == "nl_hwbp":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        kind = str(args.get("kind") or "exec").strip()
        size = int(args.get("size") or 1)
        return query_bridge(f"hwbp {addr} {kind} {size} confirm=1")
    if name == "nl_membp":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        size = int(args.get("size") or 1)
        kind = str(args.get("kind") or "write").strip()
        return query_bridge(f"membp {addr} {size} {kind} confirm=1")
    if name == "nl_patches":
        return query_bridge("patches")
    if name == "nl_rollback":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        if addr:
            return query_bridge(f"rollback addr {addr} confirm=1")
        index = int(args.get("index"))
        return query_bridge(f"rollback {index} confirm=1")
    if name == "nl_assemble":
        text = str(args.get("text") or "").strip()
        return query_bridge(f"assemble {text}")
    if name == "nl_asm_write":
        if not require_confirm(args):
            return json.dumps(
                {"ok": False, "error": "confirm=true required"},
                ensure_ascii=True,
            )
        addr = str(args.get("addr") or "").strip()
        text = str(args.get("text") or "").strip()
        return query_bridge(f"asmwrite {addr} {text} confirm=1")
    return json.dumps({"ok": False, "error": f"unknown tool {name}"}, ensure_ascii=True)


def handle_nl_disasm(args):
    addr = str(args.get("addr") or "").strip()
    count = int(args.get("count") or 16)
    if addr:
        return query_bridge(f"disasm {addr} {count}")
    if count != 16:
        st = query_bridge("state")
        try:
            obj = json.loads(st)
            cip = obj.get("cip") or "0"
        except Exception:
            return st
        return query_bridge(f"disasm {cip} {count}")
    return query_bridge("disasm")


def handle(msg):
    method = msg.get("method")
    msg_id = msg.get("id")
    dbg(f"handle method={method} id={msg_id} frame={_FRAME}")
    if method == "initialize":
        client_ver = ""
        try:
            client_ver = str((msg.get("params") or {}).get("protocolVersion") or "")
        except Exception:
            client_ver = ""
        proto = client_ver if client_ver.startswith("20") else "2024-11-05"
        return {
            "jsonrpc": "2.0",
            "id": msg_id,
            "result": {
                "protocolVersion": proto,
                "capabilities": {"tools": {"listChanged": False}},
                "serverInfo": {"name": "novuslab", "version": "0.3.1-waveC"},
            },
        }
    if method and str(method).startswith("notifications/"):
        return None
    if method == "ping":
        return {"jsonrpc": "2.0", "id": msg_id, "result": {}}
    if method == "tools/list":
        return {"jsonrpc": "2.0", "id": msg_id, "result": {"tools": tools_list()}}
    if method == "tools/call":
        name = (msg.get("params") or {}).get("name")
        args = (msg.get("params") or {}).get("arguments", {}) or {}
        try:
            if name == "nl_disasm":
                text = handle_nl_disasm(args)
            else:
                text = handle_tool(name, args)
        except Exception as exc:
            dbg(f"tool error: {exc}\n{traceback.format_exc()}")
            text = json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=True)
        return {"jsonrpc": "2.0", "id": msg_id, "result": tool_result(text)}
    if method in ("resources/list", "prompts/list"):
        key = "resources" if method.startswith("resources") else "prompts"
        return {"jsonrpc": "2.0", "id": msg_id, "result": {key: []}}
    if msg_id is not None:
        return {
            "jsonrpc": "2.0",
            "id": msg_id,
            "error": {"code": -32601, "message": f"unsupported method {method}"},
        }
    return None


def main():
    try:
        sys.stdout.reconfigure(write_through=True)  # type: ignore[attr-defined]
    except Exception:
        pass
    dbg(f"start pid={os.getpid()} py={sys.executable}")
    while True:
        try:
            msg = read_message()
        except Exception as exc:
            dbg(f"read_message error: {exc}\n{traceback.format_exc()}")
            break
        if msg is None:
            break
        try:
            reply = handle(msg)
        except Exception as exc:
            dbg(f"handle error: {exc}\n{traceback.format_exc()}")
            mid = msg.get("id") if isinstance(msg, dict) else None
            if mid is not None:
                reply = {
                    "jsonrpc": "2.0",
                    "id": mid,
                    "error": {"code": -32603, "message": str(exc)},
                }
            else:
                reply = None
        if reply is not None:
            try:
                write_message(reply)
            except Exception as exc:
                dbg(f"write_message error: {exc}")
                break
    dbg("exit")


if __name__ == "__main__":
    main()
