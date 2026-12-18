# -*- coding: utf-8 -*-
from pathlib import Path
import re

root = Path(r"NovusLab/src")
pat = re.compile(
    r'QStringLiteral\(\s*"([^"]*(?:D\d+\s*★|【NovusDbg】|【ForgeLab】|N-\d{2}\s|FB-[A-Za-z]|DebugBackend：)[^"]*)"\s*\)'
)
archive_kw = (
    "→ txt",
    "→ 剪贴板",
    "N-27 子集",
    "F-05",
    "F-06",
    "F-07",
    "ByMulti",
    "∩ Soft",
    "∩ HW",
    "∩ Mem",
    "导出 Soft",
    "导出 HW",
    "导出 Mem",
    "导出无条件",
    "导出有条件",
    "条件带址",
    "按址行",
    "有址断点",
    "无址断点",
    "断点条件",
    "断点址",
    "断点行",
)

hits = []
for f in sorted(root.rglob("*.cpp")):
    lines = f.read_text(encoding="utf-8", errors="replace").splitlines()
    for i, line in enumerate(lines, 1):
        for m in pat.finditer(line):
            s = m.group(1)
            if any(k in s for k in archive_kw):
                continue
            # skip comments
            if line.strip().startswith("//"):
                continue
            hits.append((str(f).replace("\\", "/"), i, s[:100]))

print("non-archive ledger", len(hits))
for h in hits[:100]:
    print(f"{h[0]}:{h[1]}: {h[2]}")
