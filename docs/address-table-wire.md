# NovusLab · 地址表（D52 / 76A 已落地）

> **已拍**：73A 主题 · 74B 含冻 · 75A∪75B 壳+核 · **76A 先核后壳同刀交付**  
> **D51 NextScan**：**手测 OK**  


> **不做**：.CT · 分组 · 指针型表行  
> **D69**：表行宽 Byte/Word/Dword/Qword（【ForgeLab】**复刻子集**；≠ 完整 addresslist） 

## 1. 现况（落地后）

| 项 | 事实 |
|----|------|
| 核 | `novus_scan::writeDword` · `DwordFreezeService`（非 UI ~150ms 写回） |
| smoke | `nl_scan_smoke`：scan + write + freeze **OK** |
| 壳 | `AddressTableClient` + `ScanModePage` 改值/冻/删；双击结果加入 |
| 会话 | 未附加 / 脱离 → `clear` 停冻 |

## 2. 流程

```text
结果双击 → 表行 → 改值写入 → 冻结/解冻 → 脱离清空
```

## 3. 手测挂账

| # | 步骤 |
|---|------|
| T1 | 附加 → 首扫 → 双击加入表 |
| T2 | 改值写入 → 目标内存变 |
| T3 | 冻结 → 外部改值被写回；解冻停止 |
| T4 | 脱离 → 表空、冻停 |

## 4. 待办

| 项 | 状态 |
|----|------|
| 76A 执行 | **手测 OK**（T1–T4 · 2026-12-12） |
| D51 | **手测 OK** |
| .CT / 分组 | 仍后 |

### 校准

| 日 | 内容 |
|----|------|
| 2026-12-12 | 76A：write/freeze 核 + 壳接线；smoke OK |
| 2026-12-12 | 手测 OK：加入→改值→冻结→脱离 |
