# 微切片 / batch 文档归档索引

> **策略（D2162 + 多维探索 B）**：`d*-batch.md` / 同构组合刀 **停止作为主开发节奏**；文件**保留**供考古，不删库。  
> **新开搞**：只写 [feature-blocks.md](feature-blocks.md) / `docs/fb-*.md`。  
> **禁止**：再跑 `_gen_d*_*.js` 类同构生成器加厚菜单/文档。

## 1. 规模（约数 · 随仓变化）

| 项 | 量级 |
|----|------|
| `docs/*.md` | 两千级（大量 batch） |
| 源码 `NovusLab/src` | 二十余对 cpp/h |
| 结论 | 文档熵 ≫ 模块数 → 生成须按 FB/脊梁，不按 batch 文件名 |

## 2. 如何查找旧切片

1. 账本 [product-decision-ledger.md](product-decision-ledger.md) 搜 `Dxxxx` 或文件名。  
2. 或 `docs/` 下按前缀：`d21*-b-batch.md`、`*export*batch.md` 等。  
3. **不要**把旧 batch 当「下一刀模板」复制；要对齐宿主能力 → 开/改 **FB**。

## 3. 归档状态

| 集合 | 状态 |
|------|------|
| D402–D2161 一带微切片与 `*-batch.md` | **已归档（只读考古）** |
| D2162 起 FB 节奏 | **现行** |
| 工程脊梁 | [novuslab-architecture.md](novuslab-architecture.md) |

## 4. 例外（仍允许写短文）

- 单个 FB 的实现说明（`fb-*.md`）  
- 事故/坑补丁（须链回 FB 或 session-contract）  
- 明确的「非同构」新能力线展开（先问是否该进 FB 排队）

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-14 | 初版索引；配合脊梁 B |
