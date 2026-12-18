# -*- coding: utf-8 -*-
from pathlib import Path

def show(path, nums):
    lines = Path(path).read_text(encoding="utf-8").splitlines()
    for n in nums:
        print(f"{path}:{n}:{lines[n-1]}")

show(r"NovusLab/src/MainWindow.cpp", [22445, 22446, 22447, 22448, 22449, 22450, 22451, 22452, 22453])
show(r"NovusLab/src/pages/ScanModePage.cpp", list(range(470, 560)))
