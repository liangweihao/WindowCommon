# NovusLab · D75 区间 Between + Float（★A+B · **手测 OK · 非宿主全集**）

> **状态说明**：`done` = 本切片手测 OK；**≠** FL 全扫描模式族。须召回对照。  
> **父**：D70/D73/D74 · F-03/F-04 · [line-L-scan.md](line-L-scan.md) · [doc-writing-rules.md](doc-writing-rules.md)  
> **已拍**：用户「测试通过」（2026-12-13）。

## 对照表（文档规则§4）

| 子项 | 宿主 | 取块 | 关系 | 仍欠宿主 |
|------|------|------|------|----------|
| **A Between** | 【ForgeLab】 | F-03/F-04 `soValueBetween`；`Scanvalue`/`Scanvalue2` | **复刻子集**（整数宽 + Float 区间） | % 区间、Bigger/Smaller 独立入口深化 |
| **B Float** | 【ForgeLab】 | F-03 `vtSingle`；IEEE754 精确位比较 | **复刻子集** + **有意差异**（无 CE 舍入窗） | Double、舍入类型、Grouped |

## 交付

| 项 | 入口 |
|----|------|
| **A** | 首扫/再次 · 区间；`10..20` |
| **B** | 宽度 · Float (4) |

**手测**：2026-12-13 **OK**

## 不做（仍可见 · 召回用）

AA · 模糊字符串 · 真.CT · 分组树 · Double · Bigger/Smaller 独立深化

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-13 | ★A+B 开搞编通；待手测 |
| 2026-12-13 | **手测 OK** |
