# -*- coding: utf-8 -*-
import re
from pathlib import Path

root = Path(r"NovusLab/src")
pat = re.compile(
    r'QStringLiteral\(\s*"([^"]*(?:D\d+|★[A-F]|【NovusDbg】|【ForgeLab】|FB-|Titan|锚定|N-0\d|R-\d+)[^"]*)"'
)
skip = re.compile(
    r"(ByMulti|nlD\d|batch\d|b\d{3,}-|L1-\d|会话账本|批\d{3,}|"
    r"exportDesc|exportNo|exportGroup|exportUngroup|exportFrozen|exportUnfrozen|"
    r"copyGrouped|copyUngroup|copyFrozen|copyUnfrozen|copyPtr|copyNoDesc|copyBoth|"
    r"D1[0-9]{2} ★A|D2[0-9]{2} ★|D[3-9]\d{2,} ★)"
)
hits = []
for p in sorted(root.rglob("*.cpp")):
    text = p.read_text(encoding="utf-8", errors="replace")
    for i, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if stripped.startswith("//"):
            continue
        m = pat.search(line)
        if not m:
            continue
        if skip.search(line):
            continue
        s = m.group(1)
        if len(s) > 100:
            s = s[:97] + "..."
        hits.append(f"{p.as_posix()}:{i}: {s}")

print(f"count={len(hits)}")
for h in hits[:60]:
    print(h)
