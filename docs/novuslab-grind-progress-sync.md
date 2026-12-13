# NovusLab · 磨合加厚进度同步 / 踩坑 / 架构注意（2026-12-13 告一段落）

> **用途**：换会话 / 换机 / 换 Agent 时的 **任务同步 SSOT**。  
> **不是**宿主全集完成声明。切片 `done` /「手测 OK」= **本切片子集** OK；**≠** NovusDbg / ForgeLab 全能力。  
> 关联：`product-decision-ledger.md` · `capability-ledger-A-novus.md`（N-27）· `capability-ledger-B-forgelab.md`（F-07）· `novuslab-session-contract.md` · `cross-machine-novuslab.md` · `uigroupmenus-debugscan-batch.md`（D312）

---

## 1. 实现进度（截点）

| 项 | 状态 |
|----|------|
| **当前开搞截点** | **D432–D461（30）★A+B** · **编通待手测**（Release 链过 + `tools/novuslab_subset_usecases.ps1` ALL PASS） |
| **上一批已手测收口** | D402–D431 · 手测 OK · 非宿主全集 |
| **更早已收口（节选）** | D312 功能划组菜单；D342–D401 行对/滤镜/批删批设 多波；D213+ Soft/HW/Mem(+typed) 粘贴/清除/按址复制导出统计… |
| **能力账本** | N-27 / F-07 记到 **D432–D461 子集编通待手测**；完整 Trace / 符号树 / CUDA / 孙项 / 真汇编码`{$}` / 完整 Map·BP·CFG·Source **仍后** |
| **低优先 open** | D-av360（360 误报）· D28（外进程传输 parked） |

### 1.1 本阶段加厚在做什么

跨 **★A（NovusDbg 断点）+ ★B（ForgeLab 地址表）** 的小切片螺旋：

- **A**：按剪贴板多址 ∩ Soft / HW / Mem / HW-W / Mem-R / Mem-X × 有条件/无条件 × 行 / 址 / 行对 × 复制 / 导出 / 计数（Ⅱ/Ⅲ/Ⅳ 多为复用同一 signal + 新菜单钮）
- **B**：冻 / 备注 / 分组 / 指针 组合上的筛选、导出、复制、批冻、批删、批设备注/分组；滤镜菜单钮切换已有 `QCheckBox`

### 1.2 代码落点（主路径）

| 区域 | 路径 |
|------|------|
| 调试页 BP 菜单 | `NovusLab/src/pages/DebugModePage.{h,cpp}` |
| 扫描页表菜单 | `NovusLab/src/pages/ScanModePage.{h,cpp}` |
| 接线 | `NovusLab/src/MainWindow.cpp`（大量 `connect`；按址逻辑多内联） |
| 地址表批 API | `NovusLab/src/backend/AddressTableClient.{h,cpp}` |
| 子集自测 | `tools/novuslab_subset_usecases.ps1` |
| 构建 | `NovusLab/build` · MSVC + **Ninja** Release；需 `vcvars`（本机常见 `E:\VS\BuildTools`） |

---

## 2. 未来规划（续作顺序）

用户口头节奏：**「手测完成 → 继续 → 一次性 N 个」**（N 已从 6→…→**30**）。Agent 默认：

1. **收口当前编通批**：切片文档 + ledger 行 →「手测 OK · 非宿主全集」+ 对照表/校准；更新 N-27 / F-07 措辞  
2. **连开下一批 ★A+B（默认 30）**：迷你效果表 + 文档 + 实现 + usecase + Release → **编通待手测**  
3. **禁止**擅自 commit/push（本轮用户已明确要求 push 除外）  
4. **禁止**把子集做成「宿主全集完成」话术  

### 2.1 建议下一批（D462+）方向（未拍板 · 仅续作线索）

| 优先 | 线索 |
|------|------|
| 近 | 继续 A 按址螺旋（类型×cond/uncond×行对/址 未覆盖组合）+ B 三元属性批设/批删/导出 |
| 中 | 菜单再压缩 / 搜索过滤；按类型「套件」入口（仍子集） |
| 后 | Trace 完整视图（D66≠全集）· 符号树 · CUDA 指针扫 · 孙项 · 真汇编码/`{$}` · 完整 CFG/Source · D28 外进程 · D-av360 |

### 2.2 任务同步口令

| 用户说 | Agent 做 |
|--------|----------|
| `手测完成 继续…（增加到 N）` | 收口上一批 → 开下一批 N 个 → 编通待手测 |
| `先告一段落` + 更新文档 / push | 写本同步文 + commit + push（本轮） |
| 单说「分析一下」 | **不**进 product-behavior-grind 写码环 |

---

## 3. 特殊架构与处理方式（续作必守）

### 3.1 切片纪律

- 每刀 **★A+B**，强制迷你效果表（选它得到 / 代价·不做 / 风险），自标 ★推荐  
- `done` ≠ 宿主全集；正文须有 **对照表**（宿主 / 取块 / 关系 / 仍欠）  
- Soft clear **不当**成 B 的对偶糊弄；B 撞车时换另一表操作（历史：D303 等）

### 3.2 UI：功能划组（D312）

- BP / 表操作按钮爆炸 → **`QToolButton` + `QMenu` InstantPopup**  
- 真实逻辑仍挂在 **隐藏 `QPushButton`**；菜单项 `click` 转发，避免重写所有 `connect`  
- `classifyBp` / `classifyTable` 按标题关键词进子菜单  

### 3.3 按址（by-multi）语义

- 剪贴板拆 `0x` 址集；与断点行 `userBreakpointRows()` 求交  
- **有条件**：行内含分隔 `"  ·  "` 且表达式非空；行对格式常 `0xADDR\texpr`  
- **无条件**：行 **不含** `"  ·  "`；行对常 `0xADDR\t-`  
- **类型前缀**：`Soft` / `HW`（含 HW-W）/ `Mem`（含 Mem-R/X）；细类型用 `HW-W` / `Mem-R` / `Mem-X` 的 `startsWith`  
- C++ 正则拆分隔：**双反斜杠** `[\\r\\n,;\\s]+`（防 C4129）

### 3.4 地址表批 API

- 谓词组合：`frozen × described × grouped × pointerBase`  
- 近年新增形态：`removeByFrozenDescribed/Grouped`、`removeByPointerDescribed/Grouped`、`setDescriptionByFrozen/Grouped`、`setGroupByFrozen/Described`、`setDescriptionByFrozenGrouped`、`setGroupByFrozenDescribed`、`setDescriptionByPointerGrouped`、`setGroupByPointerDescribed` 等  
- 滤镜：优先 **复用已有 `QCheckBox`** + 菜单钮 toggle；新三元滤镜才加 box（谨慎）

### 3.5 「Ⅱ/Ⅲ/Ⅳ」按钮

- 多为 **同一 signal 再挂一枚菜单钮**（日志 ID 可能仍标首刀号）  
- **禁止**在 `.h` 里重复声明同名 signal（会 C2535）；撞名用 `…Only2Requested` 等新名，并只让新按钮 emit 新名  

### 3.6 构建

- 改 `.h` 后 **touch** 头文件触发 MOC  
- `LNK1104`（exe 占用）→ 先 `Stop-Process NovusLab`  
- 本机常用：`vcvars64` + `cmake --build NovusLab/build --config Release -j`  
- 换机纪律见 `cross-machine-novuslab.md`（禁止只认本机盘符）

---

## 4. 踩过的坑（续作 checklist）

| 坑 | 症状 / 后果 | 处理 |
|----|-------------|------|
| **PowerShell `Set-Content` 写中文** | 文档/脚本乱码 | 用 **Node `fs.writeFileSync` UTF-8** 或 Cursor `Write`/`StrReplace` |
| **JS `String.replace` 替换串里的 `$`** | usecase 脚本被撕碎（`$'` / `$&`） | 用 **`replace(marker, () => block + marker)`**；块内 `$` 保持字面 |
| **PS 列表解包** | 函数返回单元素被拆成标量 | 调用处 **`@()`** 包一层 |
| **C++ `\s` 在普通字符串** | C4129 | 正则用 `[\\r\\n,;\\s]+` |
| **Scan 信号重名** | C2535 / MOC 双定义 | 新批用 `Only2` 后缀；旧按钮 emit 旧名、新按钮 emit 新名 |
| **usecase 用例数据互相污染** | 先 `set desc` 再测 `remove nodesc` 变 0 | **独立 `$rr` 样本**；或先测删再测设 |
| **中间点 `·` 编码** | PS `-match` 解析炸 | 复用已有 `Get-UncondByMulti` / `Get-CondByMulti`，少手写含 `·` 的新解析 |
| **CRLF vs LF 插入锚点** | 脚本插 UI 失败 | 检测 `\r\n`；锚点用稳定英文/`emit xxx` |
| **exe 锁定** | LNK1104 | 杀 `NovusLab` 再链 |
| **「编通」当「手测 OK」** | 账本撒谎 | 编通只标 **编通待手测**；用户声明手测完成再收口 |

---

## 5. 自测与交付口径

```powershell
# 子集逻辑（不启 UI）
powershell -NoProfile -File E:\code\WindowCommon\tools\novuslab_subset_usecases.ps1

# Release（示例：已有 Ninja build 目录）
# 先 Stop-Process NovusLab；touch 相关 .h；vcvars + cmake --build
```

交付话术模板：

> **Dxxx–Dyyy（N）已编通，待手测。**  
> 上一批已收手测 OK（≠宿主全集）；本批要点…；usecase ALL PASS；Release 链过；N-27/F-07 已记子集编通待手测。

---

## 6. 本轮告一段落清单（2026-12-13）

- [x] D432–D461 实现 + usecase + Release  
- [x] 本同步文档落盘  
- [ ] 用户手测 D432–D461  
- [ ] 下一批 D462+（待「手测完成 继续」）  
- [ ] D-av360 / D28 / Trace·符号·CUDA 等后置项  

**校准**

| 日 | 内容 |
|----|------|
| 2026-12-13 | 加厚螺旋推至 D461 编通；告一段落；本文作同步 SSOT |
