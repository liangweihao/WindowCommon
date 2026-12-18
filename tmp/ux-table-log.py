# -*- coding: utf-8 -*-
from pathlib import Path

# --- AddressTableClient first-path logs ---
at = Path(r"NovusLab/src/backend/AddressTableClient.cpp")
t = at.read_text(encoding="utf-8")
at_repls = [
    (
        'QStringLiteral("AddressTable：已删冻结行 %1（D111 ★B）")',
        'QStringLiteral("已删冻结行 %1")',
    ),
    (
        'QStringLiteral("AddressTable：已删未冻行 %1（D116 ★B）")',
        'QStringLiteral("已删未冻行 %1")',
    ),
    (
        'QStringLiteral("AddressTable：再加入 %1（D115 ★B）")',
        'QStringLiteral("再加入 %1")',
    ),
    (
        'QStringLiteral("AddressTable：反转冻结 成功 %1 / 失败 %2（D138 ★B）")',
        'QStringLiteral("反转冻结 成功 %1 / 失败 %2")',
    ),
    (
        'QStringLiteral("AddressTable：全折 %1 组（D120 ★B）")',
        'QStringLiteral("全折 %1 组")',
    ),
    (
        'QStringLiteral("AddressTable：全展（D120 ★B）")',
        'QStringLiteral("全展")',
    ),
    (
        'QStringLiteral("AddressTable：已清分组 %1 行（D121 ★B）")',
        'QStringLiteral("已清分组 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：已清备注 %1 行（D123 ★B）")',
        'QStringLiteral("已清备注 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：已删无备注行 %1（D135 ★B）")',
        'QStringLiteral("已删无备注行 %1")',
    ),
    (
        'QStringLiteral("AddressTable：已删无分组行 %1（D139 ★B）")',
        'QStringLiteral("已删无分组行 %1")',
    ),
]
n = 0
for a, b in at_repls:
    c = t.count(a)
    if not c:
        print("MISS at:", a[:70])
    else:
        t = t.replace(a, b)
        n += c
        print("ok at", c)
at.write_text(t, encoding="utf-8")
print("AddressTableClient", n)

# --- MainWindow first-path table/scan logs (not BP archive ★A deep wall) ---
mw = Path(r"NovusLab/src/MainWindow.cpp")
m = mw.read_text(encoding="utf-8")
mw_repls = [
    (
        'QStringLiteral("AddressTable：删冻行 %1（D111 ★B）")',
        'QStringLiteral("已删冻结行 %1")',
    ),
    (
        'QStringLiteral("AddressTable：删未冻行 %1（D116 ★B）")',
        'QStringLiteral("已删未冻行 %1")',
    ),
    (
        'QStringLiteral("AddressTable：已粘贴备注（D118 ★B）")',
        'QStringLiteral("已粘贴备注")',
    ),
    (
        'QStringLiteral("已复制冻址 %1 行（D119 ★B）")',
        'QStringLiteral("已复制冻址 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：清分组 %1 行（D121 ★B）")',
        'QStringLiteral("已清分组 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：统计 行=%1 冻=%2（D122 ★B）")',
        'QStringLiteral("地址表 行=%1 冻=%2")',
    ),
    (
        'QStringLiteral("AddressTable：清备注 %1 行（D123 ★B）")',
        'QStringLiteral("已清备注 %1 行")',
    ),
    (
        'QStringLiteral("已复制未冻址 %1 行（D125 ★B）")',
        'QStringLiteral("已复制未冻址 %1 行")',
    ),
    (
        'QStringLiteral("已复制全部表址 %1 行（D126 ★B）")',
        'QStringLiteral("已复制全部表址 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：已粘贴分组（D127 ★B）")',
        'QStringLiteral("已粘贴分组")',
    ),
    (
        'QStringLiteral("已复制分组名 %1 个（D130 ★B）")',
        'QStringLiteral("已复制分组名 %1 个")',
    ),
    (
        'QStringLiteral("已复制有备注址 %1 行（D132 ★B）")',
        'QStringLiteral("已复制有备注址 %1 行")',
    ),
    (
        'QStringLiteral("已复制有分组址 %1 行（D133 ★B）")',
        'QStringLiteral("已复制有分组址 %1 行")',
    ),
    (
        'QStringLiteral("扫描：结果统计 行=%1（D136 ★B）")',
        'QStringLiteral("扫描结果 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：备注统计 有=%1 无=%2（D137 ★B）")',
        'QStringLiteral("备注 有=%1 无=%2")',
    ),
    (
        'QStringLiteral("AddressTable：反转冻结 %1 行（D138 ★B）")',
        'QStringLiteral("反转冻结 %1 行")',
    ),
    (
        'QStringLiteral("AddressTable：分组统计 有组行=%1 无组行=%2 组数=%3（D140 ★B）")',
        'QStringLiteral("分组 有组行=%1 无组行=%2 组数=%3")',
    ),
]
# Also catch clear groups MW if wording differs
n2 = 0
miss = []
for a, b in mw_repls:
    c = m.count(a)
    if not c:
        miss.append(a[:72])
    else:
        m = m.replace(a, b)
        n2 += c
        print("ok mw", c, "->", b[16:40])
mw.write_text(m, encoding="utf-8")
print("MainWindow", n2)
if miss:
    print("MISS mw", len(miss))
    for x in miss:
        print(" ", x)
