# NovusLab 应用图标

## 定稿方向

| 项 | 取值 |
|----|------|
| 字标 | **N**（NovusLab） |
| 底 | `#1E1E1A` |
| 主色 | `#58C5E7`（调试青） |
| 点缀 A | 断点菱形 `#CC7832` |
| 点缀 B | 扫描准星 `#FFC66D` |

## 文件

| 文件 | 用途 |
|------|------|
| `novuslab.svg` | 矢量源 |
| `novuslab.ico` | EXE 壳图标（多尺寸） |
| `novuslab-{16,24,32,48,64,128,256}.png` | 栅格 |
| `novuslab.png` | =256，qrc 兜底 |
| `render-icon.ps1` | 重渲 PNG/ICO（System.Drawing，无 pip） |
| `novuslab-icon-n.jpg` | 概念参考 |

## 接线

- Qt 运行时：`resources/novuslab.qrc` → `main.cpp` `QApplication::setWindowIcon` / `MainWindow::setWindowIcon`
- EXE：`resources/novuslab.rc` → CMake `target_sources`（WIN32）

重渲：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File NovusLab\resources\icons\render-icon.ps1
```
