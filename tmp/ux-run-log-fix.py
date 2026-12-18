# -*- coding: utf-8 -*-
from pathlib import Path

p = Path(r"NovusLab/src/backend/DebugBackendClient.cpp")
t = p.read_text(encoding="utf-8")
reps = [
    ("DebugBackend：pause 失败 · ThreaderPauseProcess 返回 false", "暂停失败"),
    ("DebugBackend：pause · ThreaderPauseProcess", "正在暂停…"),
    ("DebugBackend：条件为假，穿过 @ 0x%1", "断点：条件为假，穿过 @ 0x%1"),
    ("DebugBackend：DebugLoop 结束（%1）", "调试循环结束（%1）"),
    ("DebugBackend：%1 CIP=0x%2", "%1 CIP=0x%2"),
    ("Init 首停", "首停"),
    ("DebugBackend：pause 失败 · 未在调试", "暂停：请先进入调试"),
    ("DebugBackend：pause · 已停住，刷新当前指令", "暂停：已经停住，刷新当前指令"),
]
for a, b in reps:
    c = t.count(a)
    print(f"{c}\t{a[:40]}...")
    if c:
        t = t.replace(a, b)
p.write_text(t, encoding="utf-8")
left = [ln.strip() for ln in t.splitlines() if "DebugBackend：" in ln and "QStringLiteral" in ln]
print("left=", len(left))
for ln in left[:20]:
    print(ln[:140])
