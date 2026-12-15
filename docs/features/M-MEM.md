# M-MEM · 内存 · 图 · Dump

> **任务枢纽**（磨合确认 A · 2026-12-15）  
> 两大类：**已完成** / **待办**。交叉只引用，不双开主责。

## 范围

Memory Map/Dump、内存图常驻

## 附件 / FB 文档

- [fb-map-dump.md](fb-map-dump.md)（Map/Dump · 过滤 · 节名 · 改保护）
- [fb-dump-ascii-runs.md](fb-dump-ascii-runs.md)（宜择机并入 map-dump）

## 交叉引用

- M-CPU（跳转）
- M-MOD（模块区间）
- M-THR（栈槽 / CSP · 已在 THR 面落地）

## 已完成

| ID | 域 | 要点 |
|----|----|------|
| W4-121 | MEM | buildMemoryMapRows |
| W4-122 | MEM | 常驻列表 |
| W4-123 | MEM | 刷新 |
| W4-124 | MEM | 未调试 |
| W4-125 | MEM | 随刷新 |
| W4-126 | MEM | 空图 |
| W4-127 | MEM | 与Map工作区对齐 |
| W4-128 | MEM | 导出需求 |
| W4-129 | MEM | 过滤需求 |
| W4-130 | MEM | 文档 |
| W4-131 | MEM | buildMemoryMapRows（去重并入） |
| W4-132 | MEM | 常驻列表（去重并入） |
| W4-134 | MEM | 未调试（去重并入） |
| W4-135 | MEM | 随刷新（去重并入） |
| W4-136 | MEM | 空图（去重并入） |
| W4-137 | MEM | 与Map工作区对齐（去重并入） |
| W4-138 | MEM | 导出需求（去重并入） |
| W4-139 | MEM | 过滤需求（去重并入） |
| W4-140 | MEM | 文档（去重并入） |
| R-301 | MEM | Dump（选中/工作台） |
| R-302 | MEM | Map（常驻 + 工作台） |
| R-303 | MEM | 栈槽（交叉 M-THR） |
| R-304 | MEM | 栈导出（视图菜单已有） |
| R-305 | MEM | CSP 跟随（栈 Dump） |
| R-306 | MEM | 读写失败提示（试读不可读明文） |
| R-307 | MEM | 对齐（工作台分栏） |
| R-308 | MEM | 导出 |
| R-309 | MEM | 复制 |
| R-310 | MEM | 刷新 |
| R-531 | DUMP | Dump 提取 ≥4 可打印串 |
| R-532 | DUMP | `; ascii: "…"` 旁注行 |
| R-533 | DUMP | 工作台勾选开关 |
| R-534 | DUMP | 附加态 Dump 同步 |
| R-535 | DUMP | 导出/复制含旁注 |
| R-536 | DUMP | 无串诚实（仅 hex） |
| R-537 | DUMP | 性能帽（每窗串上限） |
| R-538 | DUMP | 文档 |
| R-541 | MAP | 勾选「可执行」过滤 |
| R-542 | MAP | 勾选「可写」过滤 |
| R-543 | MAP | 勾选「只读」过滤 |
| R-544 | MAP | 与子串过滤叠加 |
| R-545 | MAP | 全不勾=全显 |
| R-546 | MAP | 无命中诚实文案 |
| R-547 | MAP | 着色不回归 |
| R-548 | MAP | 文档对照 [fb-map-dump.md](fb-map-dump.md) |
| R-621 | MAP | 内存图行附节名列（有则显示） |
| R-622 | MAP | 无节名诚实空/「—」 |
| R-623 | MAP | 节名参与子串过滤 |
| R-624 | MAP | 与保护勾选叠加 |
| R-625 | MAP | 复制/导出行含节名 |
| R-626 | MAP | 刷新后节名不丢 |
| R-627 | MAP | 附加/调试态均可（有模块映射时） |
| R-628 | MAP | 文档对照 [fb-map-dump.md](fb-map-dump.md) |
| R-661 | MAP | 选中映射行可改保护 |
| R-662 | MAP | 常用档：R / RW / RX / RWX（及本已有枚举对齐） |
| R-663 | MAP | VirtualProtectEx；失败 ACCESS_DENIED 明文 |
| R-664 | MAP | 闸停可写才可操作 |
| R-665 | MAP | 底栏结论：成功/失败 |
| R-666 | MAP | 改后刷新图与保护列；过滤仍有效 |
| R-667 | MAP | 无选中诚实提示 |
| R-668 | MAP | 文档对照 [fb-map-dump.md](fb-map-dump.md) |
| R-741 | DUMP | 工作台「写选中/写字节」闸停可用不回归；加「跟 CSP」旁钮若缺 |
| R-742 | DUMP | 跟 CIP / 跟 CSP 一键跳工作台 |
| R-743 | DUMP | 未调试诚实拒 |
| R-744 | DUMP | 跳转后刷新 hex |
| R-745 | DUMP | 与常驻图 Dump选中不打架 |
| R-746 | DUMP | 本刀不做多类型 Dump 窗 |
| R-747 | DUMP | 本刀不做跟随多寄存器多窗 |
| R-748 | DUMP | 加厚 [fb-map-dump.md](fb-map-dump.md) |

### 已交付能力摘要（代码侧，待统一编译验证）

- 2026-12-15 Map/Dump 常驻 + 保护过滤/节名/改保护 + ASCII 旁注；统一见 [fb-map-dump.md](fb-map-dump.md)（ASCII 细节暂 [fb-dump-ascii-runs.md](fb-dump-ascii-runs.md)，宜并入）。
- 2026-12-15 **编通待手测**：Dump 跟 CIP/CSP R-741～748。

## 待办

（空）

## 说明

本文件两大类：**已完成** / **待办**。架构见 [`../arch/`](../arch/)。

```mermaid
flowchart LR
  A[刷新内存图] --> B[过滤]
  B --> C[双击/Dump选中]
  C --> D[MapDump工作台]
  B --> E[复制/导出]
```
