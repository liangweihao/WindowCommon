# NovusLab · 换机运行 / 编译（必考虑）

> **本机绿 ≠ 可交付。** 另一台干净 Windows 必须能按脚本配环境并编过。  
> 产品壳：`NovusLab/` · 决策：[product-decision-ledger.md](product-decision-ledger.md)

## 硬原则

1. **禁止**只写死本机 `C:\Qt\...` 当唯一真相；用 `scripts/init-env.ps1` 探测或安装，并生成 **gitignore 的** `.local/env.ps1`。  
2. **Qt 可装在仓外工具目录**：默认 `WindowCommon/.tooling/Qt`（gitignore），换机重跑 init 即可。  
3. 编完用 **windeployqt** 把 Qt DLL 放到 exe 旁，换机解压/拷贝 `build/Release` 才可能直接跑。  
4. 引擎后端（调试/扫描外进程）以后同样要进便携清单；M0 桩阶段先保证 **壳可编可跑**。  
5. **D42**：Titan/Zydis 走仓内 **vendor 拷贝**（见 [engine-vendor-copy.md](engine-vendor-copy.md)），换机**不**依赖本机 `D:\code\NovusDbg` 路径；拷贝树须进仓或发布清单。

## 换机最小步骤

```powershell
cd <clone>\WindowCommon\NovusLab
powershell -ExecutionPolicy Bypass -File .\scripts\init-env.ps1
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
# 可选：-Run 启动；-Clean 清 build
```

### init-env 会做什么

| 检查 | 缺了怎么办 |
|------|------------|
| CMake | `winget install Kitware.CMake` |
| VS 2022 + MSVC x64 | Build Tools / VS，workload **Desktop development with C++** |
| Qt 6 Widgets (msvc2022_64) | 用 Python `aqtinstall` 装到 `.tooling/Qt`（需网络） |
| 写出 `.local/env.ps1` | 含 `CMAKE_PREFIX_PATH` / `NOVUSLAB_QT_PREFIX` |

可选参数：`-QtVersion 6.8.3` · `-QtRoot D:\Qt` · `-SkipQtInstall`（只检测）。

> Windows PowerShell 5.1：脚本请保持 **UTF-8 BOM**（仓库内 `init-env.ps1` / `build.ps1` 已按此保存）。无 BOM 时中文注释可能导致解析失败。

### build 会做什么

1. 加载 `.local/env.ps1`  
2. `cmake -G "Visual Studio 17 2022" -A x64`  
3. `cmake --build --config Release`  
4. `windeployqt` 部署运行时到 exe 旁  

## 换机冒烟（编完 30 秒）

1. `build\Release\NovusLab.exe` 能开窗（标题 NovusLab）。  
2. 见会话条 + Tab「调试 A / 扫描 B / 检视 W」。  
3. 未附加时空态有「附加进程」；切 B 有横幅不藏模式。  
4. 点灰「Graph」弹出账本 ID。  
5. 附加桩后，B 扫一个值能出桩结果（可切去 A 再回来）。  

## 不要提交

| 路径 | 原因 |
|------|------|
| `NovusLab/.local/` | 本机 Qt 路径 |
| `WindowCommon/.tooling/` | aqt 下载的 Qt |
| `NovusLab/build/` | 构建树 |

## Agent / 人自检

- [ ] 换机或清 `.local` 后，只靠 `init-env.ps1` + `build.ps1` 能编  
- [ ] README 构建节指向脚本，不写死唯一盘符  
- [ ] 便携试跑用 windeployqt 后的目录，不依赖「碰巧系统 PATH 有 Qt」  
