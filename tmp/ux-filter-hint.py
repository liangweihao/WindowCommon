# -*- coding: utf-8 -*-
from pathlib import Path

sp = Path(r"NovusLab/src/pages/ScanModePage.cpp")
t = sp.read_text(encoding="utf-8")

# First-screen address-table filter compound tips only (export/copy archive walls parked).
repls = {
    'QStringLiteral("D160 ★B：【ForgeLab】F-06∩F-05 · 只显示同时含 [冻] 与 [g:] 行")':
        'QStringLiteral("只显示既冻结又有分组的行")',
    'QStringLiteral("D162 ★B：【ForgeLab】F-06∩F-05 · 只显示同时含 [冻] 与「…」行")':
        'QStringLiteral("只显示既冻结又有备注的行")',
    'QStringLiteral("D214 ★B：【ForgeLab】F-06∩F-05 · 只显示 冻∧¬desc 行")':
        'QStringLiteral("只显示冻结且没有备注的行")',
    'QStringLiteral("D216 ★B：【ForgeLab】F-06∩F-05 · 只显示 冻∧¬group 行")':
        'QStringLiteral("只显示冻结且没有分组的行")',
    'QStringLiteral("D217 ★B：【ForgeLab】F-06∩F-05 · 只显示 ¬冻∧¬group 行")':
        'QStringLiteral("只显示未冻结且没有分组的行")',
    'QStringLiteral("D164 ★B：【ForgeLab】F-06∩F-05 · 只显示无 [冻] 且含 [g:] 行")':
        'QStringLiteral("只显示未冻结且有分组的行")',
    'QStringLiteral("D165 ★B：【ForgeLab】F-06∩F-05 · 只显示无 [冻] 且含「…」行")':
        'QStringLiteral("只显示未冻结且有备注的行")',
    'QStringLiteral("D215 ★B：【ForgeLab】F-06∩F-05 · 只显示 ¬冻∧¬desc 行")':
        'QStringLiteral("只显示未冻结且没有备注的行")',
    'QStringLiteral("D218 ★B：【ForgeLab】F-05 · 只显示 desc∧group 行")':
        'QStringLiteral("只显示既有备注又有分组的行")',
    'QStringLiteral("D219 ★B：【ForgeLab】F-05 · 只显示 ¬desc∧group 行")':
        'QStringLiteral("只显示没有备注但有分组的行")',
    'QStringLiteral("D220 ★B：【ForgeLab】F-05 · 只显示 desc∧¬group 行")':
        'QStringLiteral("只显示有备注但没有分组的行")',
    'QStringLiteral("D221 ★B：【ForgeLab】F-05 · 只显示 ¬desc∧¬group 行")':
        'QStringLiteral("只显示既没有备注也没有分组的行")',
    'QStringLiteral("D167 ★B：【ForgeLab】F-06∩F-07 · 只显示同时含 [冻] 与 [ptr] 行")':
        'QStringLiteral("只显示既冻结又是指针基的行")',
    'QStringLiteral("D169 ★B：【ForgeLab】F-06∩F-07 · 只显示无 [冻] 且含 [ptr] 行")':
        'QStringLiteral("只显示未冻结且是指针基的行")',
    'QStringLiteral("D197 ★B：【ForgeLab】F-06∩F-07 · 只显示 ¬冻∧¬ptr 行")':
        'QStringLiteral("只显示未冻结且不是指针基的行")',
    'QStringLiteral("D198 ★B：【ForgeLab】F-06∩F-07 · 只显示 冻∧¬ptr 行")':
        'QStringLiteral("只显示冻结且不是指针基的行")',
    'QStringLiteral("D171 ★B：【ForgeLab】F-05∩F-07 · 只显示同时含 [g:] 与 [ptr] 行")':
        'QStringLiteral("只显示既有分组又是指针基的行")',
    'QStringLiteral("D173 ★B：【ForgeLab】F-05∩F-07 · 只显示同时含「…」与 [ptr] 行")':
        'QStringLiteral("只显示既有备注又是指针基的行")',
    'QStringLiteral("D211 ★B：【ForgeLab】F-05∩F-07 · 只显示 ¬desc∧ptr 行")':
        'QStringLiteral("只显示没有备注但是指针基的行")',
    'QStringLiteral("D175 ★B：【ForgeLab】F-05∩F-07 · 只显示无 [g:] 且含 [ptr] 行")':
        'QStringLiteral("只显示没有分组但是指针基的行")',
    'QStringLiteral("D199 ★B：【ForgeLab】F-05∩F-07 · 只显示 ¬group∧¬ptr 行")':
        'QStringLiteral("只显示没有分组且不是指针基的行")',
    'QStringLiteral("D200 ★B：【ForgeLab】F-05∩F-07 · 只显示 group∧¬ptr 行")':
        'QStringLiteral("只显示有分组但不是指针基的行")',
    'QStringLiteral("D201 ★B：【ForgeLab】F-05∩F-07 · 只显示 desc∧¬ptr 行")':
        'QStringLiteral("只显示有备注但不是指针基的行")',
    'QStringLiteral("D202 ★B：【ForgeLab】F-05∩F-07 · 只显示 ¬desc∧¬ptr 行")':
        'QStringLiteral("只显示没有备注且不是指针基的行")',
}

n = 0
miss = []
for a, b in repls.items():
    c = t.count(a)
    if c:
        t = t.replace(a, b)
        n += c
        print(f"ok {c}: {b[16:48]}...")
    else:
        miss.append(a[:72])

sp.write_text(t, encoding="utf-8")
print("scan replacements", n)
if miss:
    print("MISS", len(miss))
    for m in miss:
        print(" ", m)

# leftover D★ filter tips in the filter-checkbox neighborhood (before addressTable_)
idx = t.find("addressTable_ = new QListWidget")
head = t[:idx] if idx > 0 else t
left = [x for x in head.split("setToolTip") if "D1" in x or "D2" in x]
print("leftover tip blobs near filters:", len(left))
for blob in left:
    if "QStringLiteral" in blob:
        start = blob.find('QStringLiteral("')
        if start >= 0:
            end = blob.find('")', start)
            print(" ", blob[start : end + 2][:100])

# MainWindow log export dialog title
mw = Path(r"NovusLab/src/MainWindow.cpp")
mt = mw.read_text(encoding="utf-8")
old_title = 'QStringLiteral("导出日志（D95 · N-06 子集）")'
new_title = 'QStringLiteral("导出日志")'
c = mt.count(old_title)
mt = mt.replace(old_title, new_title)
mw.write_text(mt, encoding="utf-8")
print("log export title", c)
