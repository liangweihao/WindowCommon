# -*- coding: utf-8 -*-
from pathlib import Path
import re

# Focus: setToolTip / setWindowTitle / setPlaceholder / first-path appendLog
# Skip archive export/copy walls and deep D255+

root = Path(r"NovusLab/src")
tip_pat = re.compile(
    r'set(?:ToolTip|WindowTitle|PlaceholderText|StatusTip)\(\s*(?:\n\s*)?QStringLiteral\("([^"]+)"\)',
    re.M,
)
log_pat = re.compile(r'(?:appendLog|emit log)\(\s*QStringLiteral\("([^"]*(?:D\d+\s*★|【)[^"]*)"')

archive = (
    "→ txt",
    "→ 剪贴板",
    "N-27",
    "F-05",
    "F-06",
    "F-07",
    "ByMulti",
    "导出 Soft",
    "导出 HW",
    "导出 Mem",
    "条件带址",
    "按址行",
)

tips = []
logs = []
for f in sorted(root.rglob("*.cpp")):
    text = f.read_text(encoding="utf-8", errors="replace")
    rel = str(f).replace("\\", "/")
    for m in tip_pat.finditer(text):
        s = m.group(1)
        if "D" not in s and "★" not in s and "【" not in s and "FB-" not in s and "N-" not in s:
            continue
        if any(k in s for k in archive):
            continue
        # line number approx
        line = text[: m.start()].count("\n") + 1
        tips.append((rel, line, s[:110]))
    for m in log_pat.finditer(text):
        s = m.group(1)
        if any(k in s for k in archive):
            continue
        if "D2" in s and any(x in s for x in ("D25", "D26", "D27", "D28", "D29", "D3", "D4")):
            continue  # deep compound
        line = text[: m.start()].count("\n") + 1
        logs.append((rel, line, s[:110]))

print("=== tips remaining (non-archive)", len(tips))
for h in tips[:60]:
    print(f"{h[0]}:{h[1]}: {h[2]}")
print("=== logs remaining (non-archive mid)", len(logs))
for h in logs[:40]:
    print(f"{h[0]}:{h[1]}: {h[2]}")
