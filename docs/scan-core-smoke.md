# NovusLab · 扫核冒烟刀（D48 / 58A）

> **分刀**：先 C++ 精确值扫核 + 编通/冒烟；**不**接 ScanMode UI、**不**换假桩。  
> 父：D47 · D46（H1+E1）· 镜像 D44  
> 对照：G2 `firstscan(soExactValue, vtDword)` · [line-L-scan.md](line-L-scan.md)

## 1. 现况

| 项 | 事实 |
|----|------|
| 壳 | `ScanWorkerClient` 仍假桩（本刀未接） |
| 扫核 | `third_party/novus_scan` · `ExactDwordScanner` · `nl_scan_smoke` |
| 编通 | **已过**（2026-12-12）：Release + smoke `found=1` OK |

## 2. 流程说明（改后 · 本刀）

```text
新建 WC 内 C++ 扫核（建议 third_party/novus_engine 旁或 NovusLab/src/scan）
  → API：按 pid 自开柄（H1）→ 精确值 dword 扫 → 返回 hits / 可 cancel
  → 冒烟可执行文件（可自建小靶或扫自身/已知进程）
  → Release 编过 + smoke 跑通
  → 停：不改 ScanModePage / 不换假桩
```

## 3. 「编通」验收（D48）

| 过 | 不过 |
|----|------|
| 扫核静态/目标进 CMake，Release 编过 | 只写了头没进工程 |
| smoke：对已知 dword 模式能出 ≥1 hit 或诚实 0 + 日志 | 假随机 hits |
| 柄：OpenProcess 失败 → 明确错误，不崩 |  silently 空 |
| **未**改 B 模式 UI / SessionPhase | 顺手换假桩（那是下一刀） |

## 4. 本刀不做

NextScan · 地址表 · 外进程 · Delphi · 改 ForgeLab 主树 · L-调试接壳

## 5. 待办

| 顺序 | 项 |
|------|-----|
| 0 | 本文 + D48 |
| 1 | 执行扫核+smoke → **已过** |
| 2 | 再刀：接 `ScanWorkerClient` 换假桩 → **D49** · [scan-stub-replace.md](scan-stub-replace.md) |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D48/58A：先核后壳；验收表 |
| 2026-12-12 | 59A：`novus_scan` + `nl_scan_smoke` OK；壳未接 |
