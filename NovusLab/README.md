# NovusLab

WindowCommon 产品壳（临时代号）。统一 UI：调试 A（Novus 血统）+ 扫描 B（ForgeLab 血统）+ 检视 W（WC）。

## 已拍板（摘要）

见 `../docs/product-decision-ledger.md` · 线框 `../docs/product-shell-wireframe.md` · M0 `../docs/milestone-M0.md`  
**引擎准备（核心优先复用）：** [`../docs/m0-engine-prep.md`](../docs/m0-engine-prep.md) · 协议 [`protocols/backend-v0.md`](protocols/backend-v0.md)  
**换机必读：** [`../docs/cross-machine-novuslab.md`](../docs/cross-machine-novuslab.md)

- 壳：**Qt Widgets + MSVC**
- 引擎：**外进程**调试后端 + 外进程扫描 worker（不嵌宿主窗）
- M0：附加 / PE / A 子集 / **真扫描→表** / 灰锚 / 断开只读

## 目录

```text
NovusLab/
  CMakeLists.txt
  scripts/init-env.ps1   # 换机：探测/安装 CMake·MSVC·Qt → .local/env.ps1
  scripts/build.ps1      # 配置 + 编译 + windeployqt
  src/                   # 壳 UI + 会话 + 后端客户端桩
  protocols/             # 外进程消息约定（草稿）
```

## 换机 / 本机：初始化 + 编译

**不要假设**别人机器已有 Qt。每次新机或清环境：

```powershell
cd <repo>\WindowCommon\NovusLab
powershell -ExecutionPolicy Bypass -File .\scripts\init-env.ps1
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
# 编完启动：
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1 -Run
```

- Qt 默认装到 `WindowCommon/.tooling/Qt`（gitignore；可用 `-QtRoot` 改）。  
- 本机路径写入 `NovusLab/.local/env.ps1`（**勿提交**）。  
- 需要：网络（首次下 Qt）· Python3（aqtinstall）· VS 2022 Build Tools/VS（MSVC）· CMake。

### 缺组件时（init 会提示）

| 缺什么 | 建议 |
|--------|------|
| CMake | `winget install Kitware.CMake` |
| MSVC | `winget install Microsoft.VisualStudio.2022.BuildTools`（勾选 C++ 桌面） |
| Python | `winget install Python.Python.3.12` |
| Qt | init 脚本用 `aqtinstall` 自动装（或官方 Online Installer） |

## 当前进度

| 项 | 状态 |
|----|------|
| 主铬 / A·B·W / 空态 / 灰锚说明 | 骨架已起 |
| init-env / build / 换机文档 | 已加 |
| 真附加 / 调试后端 / 扫描 worker | 桩；对接序见 `docs/m0-engine-prep.md` §8 |
| 链 WindowCommon `wc_pe` | 待接（W1） |
