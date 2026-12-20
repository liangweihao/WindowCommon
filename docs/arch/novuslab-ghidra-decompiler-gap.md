# NovusLab × Fathom/Ghidra 反编译 — 接入差距表

> 状态：**最小切片已接线**（2026-12-20）。对照源：[EGKrb/Fathom](https://github.com/EGKrb/Fathom) `decompiler`（形状）· NSA Ghidra Apache 子集 · Lab `DebugBackendClient`。  
> **禁止**把 Fathom GPL `plugin.cpp` 拷进仓；Lab 适配自写。

## 1. 已落地

| 项 | 落点 |
|----|------|
| Apache 子集钉版 | `third_party/ghidra_decompiler/ghidra/` · `VENDOR_SOURCE.txt` · `fetch-ghidra.ps1` |
| CMake | `ghidra_decomp` OBJECT + `ghidra_sleigh` → `decompiler/*.sla`；POST_BUILD 拷到 exe 旁 |
| 活内存钩 | `readMemoryFill` · `enumerateReadonlyRanges` · `cIdentifierAt` |
| 适配 | `NovusLab/src/decompile/GhidraDecompileService.*`（LoadImage / Scope / Architecture） |
| 双轨 | `buildFunctionPseudocode`：Ghidra 成功则出 C；否则 CFG 抬升（头注释标明路径） |
| 开关 | `NOVUSLAB_BUILD_GHIDRA_DECOMP`（默认 ON；缺源则 WARNING） |

## 2. Fathom 钩子 → Lab（更新）

| Fathom / Ghidra 面 | Lab | 状态 |
|--------------------|-----|------|
| `loadFill` | `readMemoryFill` → Service hook | **齐** |
| `getReadonly` | `enumerateReadonlyRanges` | **齐** |
| 函数入口 | `resolveFunctionBoundsRemote` | **齐** |
| 名字 / Scope | `cIdentifierAt` + `LiveScope` | **齐（会话标签+PDB）** |
| SLEIGH + libdecomp | `third_party/ghidra_decompiler` | **齐（待本机编通）** |
| 行旁注 | `stringAt` / `nameAt` Annotate | **齐** |
| UI / MCP | 仍走 `buildFunctionPseudocode` | **无感** |

## 3. 许可证

| 件 | 许可 | 做法 |
|----|------|------|
| Ghidra decompiler / sleigh / zlib | Apache-2.0 / zlib | vendor + NOTICE |
| Fathom 插件包装 | GPL-3.0 | **不拷**；只学接线形状 |
| Lab 适配与钩子 | 自有 | `GhidraDecompileService` |

## 4. 手测对照（编通后）

| 宿主 | 取块 | 关系 | 仍欠 |
|------|------|------|------|
| 【自有】Lab 伪代码窗 / MCP `pseudo` | 暂停进程 CIP 函数 | Ghidra 主路径；失败回落 CFG | 与 Fathom `decompile` 同函数观感对照 |
| 【参考】Fathom Decompiler | 同址 `decompile` | 复刻子集（活内存+只读传播+符号名） | C++ print language 可选；用户标签体系仍弱于 x64dbg |

## 5. 实战挖出的优化（2026-12-20）

样本：`void L(void)` / 调用 `N(...)` / `swi(3)`（Ghidra 路径已通）。

| 需求 | 处理 |
|------|------|
| 短符号废名（L/N） | `cIdentifierAt`：&lt;3 字符强制模块茎+址；无符号亦然；MSVC 修饰名 UnDecorate |
| `swi(3)` 难读 | Annotate 旁注 `__debugbreak / int3` |
| 窗文案仍写「C++ 草稿」 | 改为 Ghidra/CFG 双轨说明 |
| MCP `nl_pseudo` 描述过时 | 已改 |
| Ghidra 卡 UI 线程 | **仍欠**（异步/忙标） |
| 附加后 MCP 再对照 | **待你附加**（本机 Computer Use 不可用） |

## 6. 仍欠

- 伪代码 **异步**（防 UI 卡顿）。  
- 可选：Ghidra C++ printer。  
- 不做 Cutter/rz-ghidra 整壳、remill/rev.ng。
