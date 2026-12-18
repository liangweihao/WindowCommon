# -*- coding: utf-8 -*-
from pathlib import Path
import re

root = Path(r"NovusLab/src")
pat = re.compile(
    r'QStringLiteral\(\s*"([^"]*(?:D\d+\s*★|★[A-F]|【NovusDbg】|【ForgeLab】|FB-[A-Z]|N-0\d|R-\d{2,}|DebugBackend：|Titan|锚定)[^"]*)"'
)
# park archive walls
skip = re.compile(
    r"(ByMulti|nlD\d|batch\d|b\d{3,}-|L1-\d|会话账本|批\d{3,}|"
    r"exportDesc|exportNoDesc|exportGroup|exportUngroup|exportFrozen|exportUnfrozen|"
    r"exportBoth|exportPtr|exportAllAddr|copyGrouped|copyUngroup|copyFrozen|copyUnfrozen|"
    r"copyPtr|copyNoDesc|copyBoth|copyGroup|copyDescPtr|rmPtr|clearPtr|setAllPtr|"
    r"D1[0-9]{2} ★A|D2[0-9]{2} ★|D[3-9]\d{2,} ★|D\d{4,}|"
    r"exportSoft|exportHw|exportMem|exportCond|exportUncond|copySoft|copyHw|copyMem|"
    r"copyCond|copyUncond|copyBp|pasteHw|pasteSoft|clearSoft|clearHw|clearMem|"
    r"AddressTable：|已导出|已复制 Soft|已复制 HW|已复制 Mem|已清 Soft|已清 HW)"
)

hits = []
for p in sorted(root.rglob("*.cpp")):
    text = p.read_text(encoding="utf-8", errors="replace")
    for i, line in enumerate(text.splitlines(), 1):
        if line.strip().startswith("//"):
            continue
        m = pat.search(line)
        if not m:
            continue
        if skip.search(line):
            continue
        s = m.group(1)
        if len(s) > 90:
            s = s[:87] + "..."
        hits.append(f"{p.as_posix()}:{i}: {s}")

print(f"count={len(hits)}")
for h in hits[:45]:
    print(h)
