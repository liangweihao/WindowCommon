# NovusLab · DLL Init（D61 · ★A **手测 OK**）

> **主题**：打开 `.dll` 真调试——对齐【NovusDbg】`InitDLLDebugW`。  
> **宿主标（D34§7）**：对齐 **【NovusDbg】**；**不是**【ForgeLab】。  
> **父**：D55 · N-01 · G1 · [debug-init.md](debug-init.md)  
> **已拍 ★A**：对话框允 dll；`InitDLLDebugW(Reserve=false)` + 现闸 → **手测 OK**（2026-12-13）。  
> **不做（仍可见）**：Reserve 开关 · READ mem · HW size · 符号 · P-cond-help  

## 验收（★A **手测 OK**）

| 过 | 不过 |
|----|------|
| 选 dll → 新会话调试且首停有反汇 | 仍拒 / 只记路径 |
| 继续/Soft/HW 仍可用 | DLL 专用半残栈 |
| Init 失败诚实问题态 | 假 Paused |
| exe Init 回归 | 回归 |

## 待办

| 顺序 | 项 |
|------|-----|
| 0–3 | 磨合 + ★A + 码 + 手测 → **done** |
| — | Reserve / READ mem / 符号仍可见 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | D60 手测 OK；开磨 D61；★A=DLL Init |
| 2026-12-13 | ★A 开搞：声明 + RESOURCES + Backend/UI |
| 2026-12-13 | ★A **手测 OK**（dll 可打开） |
