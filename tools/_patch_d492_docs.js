const fs = require('fs');

const slices = [];
const gen = fs.readFileSync('tools/_gen_d492_d541.js', 'utf8');
const re = /\{\s*d:\s*(\d+),\s*aLabel:\s*'([^']+)'[\s\S]*?bLabel:\s*'([^']+)'[\s\S]*?stem:\s*'([^']+)'/g;
let m;
while ((m = re.exec(gen))) {
  slices.push({ d: +m[1], a: m[2], b: m[3], stem: m[4] });
}
if (slices.length !== 50) throw new Error('slice parse ' + slices.length);

// ledger table + list
{
  let t = fs.readFileSync('docs/product-decision-ledger.md', 'utf8');
  if (!t.includes('| D492 |')) {
    let table = '';
    let list = '';
    for (const s of slices) {
      const title = `${s.a} + ${s.b}`;
      table += `| D${s.d} | ${title}（★A+B）；按类型套件/复合 UI **仍可见**；子集 ≠ 全集 | open | [${s.stem}-batch.md](${s.stem}-batch.md) |\n`;
      list += `D${s.d} ${title}：[${s.stem}-batch.md](${s.stem}-batch.md)（**编通待手测** · 子集）\n`;
    }
    const mark = '| D491 |';
    const idx = t.indexOf(mark);
    if (idx < 0) throw new Error('D491 row missing');
    const lineEnd = t.indexOf('\n', idx);
    t = t.slice(0, lineEnd + 1) + table + t.slice(lineEnd + 1);
    const lmark = 'D491 HW-W';
    const li = t.indexOf(lmark);
    if (li >= 0) {
      const le = t.indexOf('\n', li);
      t = t.slice(0, le + 1) + list + t.slice(le + 1);
    } else {
      t += '\n## D492–D541\n' + list;
    }
    fs.writeFileSync('docs/product-decision-ledger.md', t, 'utf8');
    console.log('ledger ok');
  } else console.log('ledger already');
}

// capability
for (const file of [
  'docs/capability-ledger-A-novus.md',
  'docs/capability-ledger-B-forgelab.md',
]) {
  let t = fs.readFileSync(file, 'utf8');
  if (!t.includes('D492–D541')) {
    t = t.replace(
      /(D462–D491[^\n|]*编通待手测)/,
      '$1；D492–D541★**子集**编通待手测'
    );
    fs.writeFileSync(file, t, 'utf8');
  }
  console.log(file, t.includes('D492–D541'));
}

// README
{
  let r = fs.readFileSync('README.md', 'utf8');
  r = r.replace(/through \*\*D491\*\*/, 'through **D541**');
  r = r.replace(/D462–D491 编通待手测/, 'D492–D541 编通待手测');
  fs.writeFileSync('README.md', r, 'utf8');
  console.log('README', r.includes('D541'));
}

const sync = `# NovusLab · 磨合加厚进度同步 / 踩坑 / 架构注意（2026-12-13 D492–D541 开搞）

> **用途**：换会话 / 换机 / 换 Agent 时的 **任务同步 SSOT**。  
> **不是**宿主全集完成声明。切片 \`done\` /「手测 OK」= **本切片子集** OK；**≠** NovusDbg / ForgeLab 全能力。  
> 关联：\`product-decision-ledger.md\` · \`capability-ledger-A-novus.md\`（N-27）· \`capability-ledger-B-forgelab.md\`（F-07）

---

## 1. 实现进度（截点）

| 项 | 状态 |
|----|------|
| **当前开搞截点** | **D492–D541（50）★A+B** · **编通待手测**（Release 链过 + \`tools/novuslab_subset_usecases.ps1\` ALL PASS） |
| **上一批** | D462–D491 · 仍 **编通待手测**（未声明「手测完成」即续开） |
| **更早** | D432–D461 编通待手测；D402–D431 手测 OK |
| **能力账本** | N-27 / F-07 记到 **D492–D541 子集编通待手测**；完整 Trace / 符号树 / CUDA / 孙项 / 真汇/\`{$}\` / 完整 Map·BP·CFG·Source **仍后** |
| **低优先 open** | D-av360 · D28 parked |

### 1.1 本批加厚

- **A**：无条件址统计/复制/导出 Ⅲ·Ⅳ；无条件行对；有条件址/行对 Ⅲ–Ⅴ（Soft/HW/Mem + typed）
- **B**：组×备注 / 指针×组·备注 冻解冻；冻×指针批删；单轴批设备注分组与清空；组×备注批删；导出/复制行·址 Ⅲ；滤镜 Ⅲ（复用 checkbox）

### 1.2 代码落点

| 区域 | 路径 |
|------|------|
| BP / 表菜单 | \`NovusLab/src/pages/DebugModePage.cpp\` · \`ScanModePage.{h,cpp}\` |
| 接线 | \`NovusLab/src/MainWindow.cpp\` |
| 生成器 | \`tools/_gen_d492_d541.js\` |
| 自测 | \`tools/novuslab_subset_usecases.ps1\` |

---

## 2. 续作

1. 手测 D492–D541（及积压 D432–D491）→ 收口「手测 OK · 非宿主全集」
2. 下一批默认再 N 刀（口令：\`手测完成 继续…增加到 N\`）
3. 禁止擅自 commit/push；禁止子集当宿主全集

### 2.1 建议 D542+（未拍板）

| 优先 | 线索 |
|------|------|
| 近 | A 按址剩余组合 + B 剩余滤镜/批删批设 |
| 中 | 菜单压缩 / 套件入口 |
| 后 | Trace·符号·CUDA·孙项·真汇/\`{$}\`·D28·D-av360 |

---

## 6. 本轮清单

- [x] 整理 D492–D541 五十刀
- [x] 文档 + 实现 + usecase + Release
- [ ] 用户手测
- [ ] 下一批 D542+

**校准**

| 日 | 内容 |
|----|------|
| 2026-12-13 | D462–D491 编通 |
| 2026-12-13 | 用户「继续开搞 50个」→ D492–D541 编通待手测 |
`;
fs.writeFileSync('docs/novuslab-grind-progress-sync.md', sync, 'utf8');
console.log('sync ok');
