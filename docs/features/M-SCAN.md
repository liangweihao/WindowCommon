# M-SCAN · 扫描与地址表（辅）

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

扫表主路径、地址表套件

## 附件 / FB 文档

- [fb-scan-core.md](fb-scan-core.md)
- [fb-table-suite.md](fb-table-suite.md)
- [fb-scan-invert-filter.md](fb-scan-invert-filter.md)
- [fb-table-refresh-values.md](fb-table-refresh-values.md)
- [fb-scan-add-selected.md](fb-scan-add-selected.md)
- [fb-aob-hit-count.md](fb-aob-hit-count.md)

## 交叉引用

- 调试主列优先；本模块为辅

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| R-471 | SCAN | 结果「反选过滤」勾选 |
| R-472 | SCAN | 显示 shown/total 计数 |
| R-473 | SCAN | 与子串过滤叠加 |
| R-474 | SCAN | 反选+空针=全显 |
| R-475 | SCAN | 无命中诚实文案 |
| R-476 | SCAN | 导出仍跟过滤源策略不回归 |
| R-477 | SCAN | 复制全部址跟可见过滤 |
| R-478 | SCAN | 文档 |
| R-511 | SCAN | 刷值可限「当前可见过滤行」 |
| R-512 | SCAN | 成功/失败/变化计数 |
| R-513 | SCAN | 变化行标记 |
| R-514 | SCAN | 底栏「结论：」一行 |
| R-515 | SCAN | 面板状态标签 |
| R-516 | SCAN | 空表/无 pid 诚实 |
| R-517 | SCAN | 刷新后列表仍跟过滤 |
| R-518 | SCAN | 文档 |
| R-551 | SCAN | 结果列表多选 |
| R-552 | SCAN | 「选中入表」按钮 |
| R-553 | SCAN | 选中行→地址表 |
| R-554 | SCAN | 指针行走既有链入表 |
| R-555 | SCAN | 无选中诚实提示 |
| R-556 | SCAN | >100 确认 |
| R-557 | SCAN | 底栏结论计数 |
| R-558 | SCAN | 文档 |
| R-591 | AOB | 记录上次 AOB 限模块名 |
| R-592 | AOB | 扫完底栏「结论：AOB 命中 N」 |
| R-593 | AOB | 结论附「限模块 X」或「全进程」 |
| R-594 | AOB | 结果区状态条同步提示 |
| R-595 | AOB | 0 命中仍给结论 |
| R-596 | AOB | 非 AOB 扫不改本提示 |
| R-597 | AOB | 对话框限模块文案加厚 |
| R-598 | AOB | 文档 |

_另见下方 FB 链接与归档 wave done 行_

### 已交付能力摘要（代码侧，待统一编译验证）

- 以 Wave2–4 落码与 FB 手测为准；细节见同目录 fb-*.md。
- 2026-12-15 结果「反选过滤」+ shown/total；见 [fb-scan-invert-filter.md](fb-scan-invert-filter.md)。
- 2026-12-15 地址表刷值加厚；见 [fb-table-refresh-values.md](fb-table-refresh-values.md)。
- 2026-12-15 选中入表；见 [fb-scan-add-selected.md](fb-scan-add-selected.md)。
- 2026-12-15 F-28 AOB 命中计数+限模块；见 [fb-aob-hit-count.md](fb-aob-hit-count.md)。

## 待办

（空）

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。
