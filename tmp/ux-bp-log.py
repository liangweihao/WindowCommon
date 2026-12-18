# -*- coding: utf-8 -*-
from pathlib import Path

mw = Path(r"NovusLab/src/MainWindow.cpp")
t = mw.read_text(encoding="utf-8")

# First-path BP action logs only (★A common). Park D177+ compound and export dialogs.
repls = [
    (
        'QStringLiteral("已复制断点址 %1 行（D122 ★A）")',
        'QStringLiteral("已复制断点址 %1 行")',
    ),
    (
        'QStringLiteral("断点：已复制列表 %1 行（D135 ★A）")',
        'QStringLiteral("已复制断点列表 %1 行")',
    ),
    (
        'QStringLiteral("断点：已复制 Soft %1 行（D137 ★A）")',
        'QStringLiteral("已复制 Soft 断点 %1 行")',
    ),
    (
        'QStringLiteral("断点：已复制 HW %1 行（D138 ★A）")',
        'QStringLiteral("已复制 HW 断点 %1 行")',
    ),
    (
        'QStringLiteral("断点：已复制 Mem %1 行（D139 ★A）")',
        'QStringLiteral("已复制 Mem 断点 %1 行")',
    ),
    (
        'QStringLiteral("断点：统计 Soft=%1 HW=%2 Mem=%3 合计=%4（D140 ★A）")',
        'QStringLiteral("断点 Soft=%1 HW=%2 Mem=%3 合计=%4")',
    ),
    (
        'QStringLiteral("断点：已复制有条件 %1 行（D141 ★A）")',
        'QStringLiteral("已复制有条件断点 %1 行")',
    ),
    (
        'QStringLiteral("断点：条件统计 有=%1 无=%2 合计=%3（D142 ★A）")',
        'QStringLiteral("条件 有=%1 无=%2 合计=%3")',
    ),
    (
        'QStringLiteral("断点：已复制无条件 %1 行（D143 ★A）")',
        'QStringLiteral("已复制无条件断点 %1 行")',
    ),
    (
        'QStringLiteral("断点：已清条件 %1 条（D151 ★A）")',
        'QStringLiteral("已清断点条件 %1 条")',
    ),
    (
        'QStringLiteral("断点：已复制 Soft 址 %1 行（D155 ★A）")',
        'QStringLiteral("已复制 Soft 址 %1 行")',
    ),
    (
        'QStringLiteral("断点：已复制 HW 址 %1 行（D156 ★A）")',
        'QStringLiteral("已复制 HW 址 %1 行")',
    ),
    (
        'QStringLiteral("断点：已复制 Mem 址 %1 行（D157 ★A）")',
        'QStringLiteral("已复制 Mem 址 %1 行")',
    ),
    (
        'QStringLiteral("断点：已粘贴条件 @ 0x%1（D158 ★A）")',
        'QStringLiteral("已粘贴条件 @ 0x%1")',
    ),
    (
        'QStringLiteral("断点：已复制选中条件（D159 ★A）")',
        'QStringLiteral("已复制选中条件")',
    ),
    (
        'QStringLiteral("断点：已清除选中条件 @ 0x%1（D161 ★A）")',
        'QStringLiteral("已清除选中条件 @ 0x%1")',
    ),
    (
        'QStringLiteral("断点：已复制选中址 0x%1（D165 ★A）")',
        'QStringLiteral("已复制选中断点址 0x%1")',
    ),
    (
        'QStringLiteral("断点：粘贴 HW 执行断 0x%1（D166 ★A）")',
        'QStringLiteral("已粘贴 HW 执行断 0x%1")',
    ),
    (
        'QStringLiteral("断点：粘贴 HW 写断 0x%1 sz1（D167 ★A）")',
        'QStringLiteral("已粘贴 HW 写断 0x%1")',
    ),
    (
        'QStringLiteral("断点：粘贴 Mem 写断 0x%1 len=0x1000（D168 ★A）")',
        'QStringLiteral("已粘贴 Mem 写断 0x%1")',
    ),
    (
        'QStringLiteral("断点：粘贴 Mem 读断 0x%1 len=0x1000（D169 ★A）")',
        'QStringLiteral("已粘贴 Mem 读断 0x%1")',
    ),
    (
        'QStringLiteral("断点：粘贴 Mem 执行断 0x%1 len=0x1000（D170 ★A）")',
        'QStringLiteral("已粘贴 Mem 执行断 0x%1")',
    ),
    (
        'QStringLiteral("断点：已清空 Soft %1 条（D171 ★A）")',
        'QStringLiteral("已清空 Soft 断点 %1 条")',
    ),
    (
        'QStringLiteral("断点：已清空 HW %1 条（D172 ★A）")',
        'QStringLiteral("已清空 HW 断点 %1 条")',
    ),
    (
        'QStringLiteral("断点：已清空 Mem %1 条（D173 ★A）")',
        'QStringLiteral("已清空 Mem 断点 %1 条")',
    ),
    (
        'QStringLiteral("断点：已清 Soft 条件 %1 条（D174 ★A）")',
        'QStringLiteral("已清 Soft 条件 %1 条")',
    ),
    (
        'QStringLiteral("断点：已清 HW 条件 %1 条（D175 ★A）")',
        'QStringLiteral("已清 HW 条件 %1 条")',
    ),
    (
        'QStringLiteral("断点：已清 Mem 条件 %1 条（D176 ★A）")',
        'QStringLiteral("已清 Mem 条件 %1 条")',
    ),
]

n = 0
miss = []
for a, b in repls:
    c = t.count(a)
    if not c:
        miss.append(a)
    else:
        t = t.replace(a, b)
        n += c
        print("ok", c, b[16:48])

mw.write_text(t, encoding="utf-8")
print("total", n)
print("miss", len(miss))
for m in miss:
    print(" ", m)
