#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""NovusLab 薄刀用例自测：对照 MainWindow/ScanModePage 谓词（非 GUI）。

覆盖：条件带址 Soft/HW/Mem 抽取；粘贴 Soft 匹配；地址表冻/备注/组筛。
跑：python tools/novuslab_subset_usecases.py
"""
from __future__ import annotations

import re
import sys

SEP = "  ·  "
ADDR_RE = re.compile(r"0x([0-9a-fA-F]+)")


def extract_cond_addr_pairs(rows: list[str], prefix: str) -> list[str]:
    """对齐 MainWindow：类型前缀 + sep 后非空表达式 + 左侧可解析 0x 址 → 0x\\texpr。"""
    pairs: list[str] = []
    for row in rows:
        if not row.startswith(prefix):
            continue
        at = row.find(SEP)
        if at < 0:
            continue
        expr = row[at + len(SEP) :].strip()
        if not expr:
            continue
        m = ADDR_RE.search(row[:at])
        if not m:
            continue
        pairs.append(f"0x{m.group(1)}\t{expr}")
    return pairs


def soft_addrs(rows: list[str]) -> set[int]:
    out: set[int] = set()
    for row in rows:
        if not row.startswith("Soft"):
            continue
        m = ADDR_RE.search(row)
        if m:
            out.add(int(m.group(1), 16))
    return out


def paste_soft_pairs(clip: str, rows: list[str]) -> int:
    """对齐 D216：仅对已有 Soft 址写入；空表达式跳过；无 Soft 匹配计 0。"""
    addrs = soft_addrs(rows)
    applied = 0
    for line in re.split(r"[\r\n]+", clip.strip()):
        line = line.strip()
        if not line or "\t" not in line:
            continue
        left, expr = line.split("\t", 1)
        expr = expr.strip()
        if not expr:
            continue
        m = ADDR_RE.search(left.strip())
        if not m:
            continue
        addr = int(m.group(1), 16)
        if addr not in addrs:
            continue
        applied += 1
    return applied


def pass_filter(text: str, idx: int, **flags: bool) -> bool:
    """对齐 ScanModePage::applyTableFilter 相关双轴筛（组头 idx<0 跳过）。"""
    if flags.get("frozen_undescribed"):
        if idx < 0:
            return False
        if " [冻]" not in text or "「" in text:
            return False
    if flags.get("unfrozen_undescribed"):
        if idx < 0:
            return False
        if " [冻]" in text or "「" in text:
            return False
    if flags.get("frozen_ungrouped"):
        if idx < 0:
            return False
        if " [冻]" not in text or " [g:" in text:
            return False
    return True


def expect(name: str, cond: bool, detail: str = "") -> None:
    if cond:
        print(f"  PASS  {name}")
    else:
        print(f"  FAIL  {name}" + (f" — {detail}" if detail else ""))
        raise AssertionError(name)


def main() -> int:
    rows = [
        "Soft 0x1000  ·  rax==1",
        "Soft 0x1001",
        "HW 0x2000  ·  [rsp]==0",
        "HW-W 0x2001  ·  1",
        "Mem-W 0x3000  ·  ecx>0",
        "Mem-R 0x3001",
        "Soft noaddr  ·  1",  # 无 0x → 不得进对
    ]
    table = [
        ("0x1 [冻] 「hp」", 0),
        ("0x2 [冻]", 1),
        ("0x3 「mp」", 2),
        ("0x4", 3),
        ("0x5 [冻] [g:boss]", 4),
        ("0x6 [冻]", 5),
        ("组头 boss", -1),
    ]

    print("D213/D214/D215 条件带址抽取")
    soft = extract_cond_addr_pairs(rows, "Soft")
    hw = extract_cond_addr_pairs(rows, "HW")
    mem = extract_cond_addr_pairs(rows, "Mem")
    expect("Soft 只 1 条带址条件", soft == ["0x1000\trax==1"], str(soft))
    expect("HW 含 HW 与 HW-W", hw == ["0x2000\t[rsp]==0", "0x2001\t1"], str(hw))
    expect("Mem 只带条件", mem == ["0x3000\tecx>0"], str(mem))
    expect("Soft 不混 HW/Mem", all(p.startswith("0x1000") for p in soft), str(soft))
    expect("无条件 Soft 不进", "0x1001" not in "".join(soft))

    print("D216 粘贴 Soft 条件带址")
    clip_ok = "0x1000\trax==2\n0x2000\tshould_skip\n0x9999\tmissing\n0x1001\t\n"
    n = paste_soft_pairs(clip_ok, rows)
    expect("只贴已有 Soft 且非空表达式", n == 1, str(n))
    expect("空剪贴板 → 0", paste_soft_pairs("", rows) == 0)
    expect("仅 HW 址 → 0", paste_soft_pairs("0x2000\tx", rows) == 0)

    print("D214/D215/D216 表筛")
    fu = [t for t, i in table if pass_filter(t, i, frozen_undescribed=True)]
    uu = [t for t, i in table if pass_filter(t, i, unfrozen_undescribed=True)]
    fg = [t for t, i in table if pass_filter(t, i, frozen_ungrouped=True)]
    expect("仅冻且无备注", fu == ["0x2 [冻]", "0x6 [冻]"], str(fu))
    expect("仅未冻且无备注", uu == ["0x4"], str(uu))
    expect("仅冻且无组", fg == ["0x1 [冻] 「hp」", "0x2 [冻]", "0x6 [冻]"], str(fg))
    expect("组头不进冻∧¬desc", all("组头" not in t for t in fu))

    print("ALL PASS")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except AssertionError:
        sys.exit(1)
