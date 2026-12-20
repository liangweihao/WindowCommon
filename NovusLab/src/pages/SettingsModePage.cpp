#include "pages/SettingsModePage.h"

#include "theme/CoderNightTheme.h"

#include <QtGlobal>
#include <QCheckBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

namespace {

QLabel* tipLabel(const QString& text, QWidget* parent) {
  auto* lab = new QLabel(text, parent);
  lab->setWordWrap(true);
  CoderNight::applyTipStyle(lab);
  return lab;
}

}  // namespace

SettingsModePage::SettingsModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);
  root->setContentsMargins(10, 10, 10, 10);
  root->setSpacing(8);

  auto* head = tipLabel(
      QStringLiteral(
          "设置 · 按功能分区。场景操作在对应页右键；顶栏只留会话与视图开关。\n"
          "本窗是配置入口，不是第二套调试主界面。【NovusDbg】/【ForgeLab】完整选项树仍欠，"
          "下面能调的是本壳已接线项；灰项进「高级」。"),
      this);
  root->addWidget(head);

  tabs_ = new QTabWidget(this);

  // —— 调试 ——
  {
    auto* page = new QWidget(tabs_);
    auto* lay = new QVBoxLayout(page);
    auto* box = new QGroupBox(QStringLiteral("调试会话"), page);
    auto* form = new QFormLayout(box);
    form->addRow(QStringLiteral("运行"),
                 tipLabel(QStringLiteral("附加 / 继续 / 步过·步进·步出在顶栏「调试」与运行条。"), box));
    form->addRow(QStringLiteral("反汇"),
                 tipLabel(QStringLiteral("跟跳、下断、分析在反汇右键；字号 Ctrl+滚轮或下方「显示」。"),
                          box));
    form->addRow(QStringLiteral("侧栏"),
                 tipLabel(QStringLiteral("断点 / 栈 / 线程 / 模块 / 寄存器… 在左右竖条点开收起。"),
                          box));
    auto* tips = new QPushButton(QStringLiteral("调试技巧…"), box);
    connect(tips, &QPushButton::clicked, this, &SettingsModePage::openDebugTipsRequested);
    form->addRow(QStringLiteral("帮助"), tips);
    lay->addWidget(box);

    auto* host = new QGroupBox(QStringLiteral("与宿主对齐（诚实）"), page);
    auto* hostLay = new QVBoxLayout(host);
    hostLay->addWidget(tipLabel(
        QStringLiteral(
            "已接子集：附加/步进/软断/反汇/调用栈/扫表 dword 等（见矩阵「已编·待手测」）。\n"
            "仍欠宿主全集：完整选项页、脚本插件、驱动、条件断点全家桶、完整 CallStack ABI…\n"
            "空着不是坏了，是还没接到本壳；点「高级」或帮助里的账本看清单。"),
        host));
    lay->addWidget(host);
    lay->addStretch(1);
    tabs_->addTab(page, QStringLiteral("调试"));
  }

  // —— 断点 ——
  {
    auto* page = new QWidget(tabs_);
    auto* lay = new QVBoxLayout(page);
    auto* box = new QGroupBox(QStringLiteral("断点"), page);
    auto* form = new QFormLayout(box);
    form->addRow(QStringLiteral("入口"),
                 tipLabel(QStringLiteral("Soft / HW / Mem / 日志：反汇右键或顶栏「断点」菜单。"), box));
    form->addRow(QStringLiteral("列表"),
                 tipLabel(QStringLiteral("左侧竖条「断点」；条件编辑在列表内。"), box));
    form->addRow(QStringLiteral("仍欠"),
                 tipLabel(QStringLiteral("【NovusDbg】完整异常过滤 UI / 断点模板库 — 未接进本设置窗。"),
                          box));
    lay->addWidget(box);
    lay->addStretch(1);
    tabs_->addTab(page, QStringLiteral("断点"));
  }

  // —— 扫表 ——
  {
    auto* page = new QWidget(tabs_);
    auto* lay = new QVBoxLayout(page);
    auto* box = new QGroupBox(QStringLiteral("扫描与地址表"), page);
    auto* form = new QFormLayout(box);
    form->addRow(QStringLiteral("入口"),
                 tipLabel(QStringLiteral("精确扫 / 再扫在「扫描」模式页；改值冻删在地址表右键。"), box));
    form->addRow(QStringLiteral("仍欠"),
                 tipLabel(QStringLiteral("【ForgeLab】指针扫 / AA / 深 Lua / 驱动扫 — 未接；灰锚见高级。"),
                          box));
    lay->addWidget(box);
    lay->addStretch(1);
    tabs_->addTab(page, QStringLiteral("扫表"));
  }

  // —— 显示（真可调）——
  {
    auto* page = new QWidget(tabs_);
    auto* lay = new QVBoxLayout(page);
    auto* box = new QGroupBox(QStringLiteral("显示"), page);
    auto* form = new QFormLayout(box);

    QSettings st;
    auto* bottom = new QCheckBox(QStringLiteral("显示底栏日志"), box);
    bottom->setChecked(st.value(QStringLiteral("ui/bottomLogVisible"), true).toBool());
    connect(bottom, &QCheckBox::toggled, this, [this](bool on) {
      QSettings().setValue(QStringLiteral("ui/bottomLogVisible"), on);
      emit toggleBottomLogRequested(on);
    });
    form->addRow(QStringLiteral("底栏"), bottom);

    auto* disasmSpin = new QSpinBox(box);
    disasmSpin->setRange(8, 28);
    disasmSpin->setValue(CoderNight::loadFontPt(QStringLiteral("disasm/fontPt"), 12));
    disasmSpin->setSuffix(QStringLiteral(" pt"));
    connect(disasmSpin, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      CoderNight::saveFontPt(QStringLiteral("disasm/fontPt"), v);
    });
    form->addRow(QStringLiteral("反汇字号"), disasmSpin);
    form->addRow(QString(),
                 tipLabel(QStringLiteral("改完后在反汇区 Ctrl+滚轮也会写回同一键；下次开窗生效或滚一下刷新。"),
                          box));

    auto* stackSpin = new QSpinBox(box);
    stackSpin->setRange(8, 28);
    stackSpin->setValue(CoderNight::loadFontPt(QStringLiteral("callstack/fontPt"), 11));
    stackSpin->setSuffix(QStringLiteral(" pt"));
    connect(stackSpin, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      CoderNight::saveFontPt(QStringLiteral("callstack/fontPt"), v);
    });
    form->addRow(QStringLiteral("调用栈字号"), stackSpin);

    auto* regsSpin = new QSpinBox(box);
    regsSpin->setRange(8, 28);
    regsSpin->setValue(CoderNight::loadFontPt(QStringLiteral("regs/fontPt"), 11));
    regsSpin->setSuffix(QStringLiteral(" pt"));
    connect(regsSpin, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      CoderNight::saveFontPt(QStringLiteral("regs/fontPt"), v);
    });
    form->addRow(QStringLiteral("寄存器字号"), regsSpin);

    auto* pseudoSpin = new QSpinBox(box);
    pseudoSpin->setRange(8, 28);
    pseudoSpin->setValue(CoderNight::loadFontPt(QStringLiteral("pseudo/fontPt"), 11));
    pseudoSpin->setSuffix(QStringLiteral(" pt"));
    connect(pseudoSpin, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      CoderNight::saveFontPt(QStringLiteral("pseudo/fontPt"), v);
    });
    form->addRow(QStringLiteral("伪代码字号"), pseudoSpin);

    auto* dumpSpin = new QSpinBox(box);
    dumpSpin->setRange(8, 28);
    dumpSpin->setValue(CoderNight::loadFontPt(QStringLiteral("dump/fontPt"), 10));
    dumpSpin->setSuffix(QStringLiteral(" pt"));
    connect(dumpSpin, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      CoderNight::saveFontPt(QStringLiteral("dump/fontPt"), v);
    });
    form->addRow(QStringLiteral("Dump 字号"), dumpSpin);
    form->addRow(QString(),
                 tipLabel(QStringLiteral("各区 Ctrl+滚轮也会写回对应键；CFG/跨模画布滚轮缩放另记。"),
                          box));

    auto* leftW = new QSpinBox(box);
    leftW->setRange(160, 900);
    leftW->setSingleStep(20);
    leftW->setValue(qBound(160, st.value(QStringLiteral("ideSideRail/leftWidth"), 300).toInt(), 900));
    leftW->setSuffix(QStringLiteral(" px"));
    connect(leftW, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      QSettings().setValue(QStringLiteral("ideSideRail/leftWidth"), v);
    });
    form->addRow(QStringLiteral("左侧栏宽"), leftW);

    auto* rightW = new QSpinBox(box);
    rightW->setRange(160, 900);
    rightW->setSingleStep(20);
    rightW->setValue(qBound(160, st.value(QStringLiteral("ideSideRail/rightWidth"), 300).toInt(), 900));
    rightW->setSuffix(QStringLiteral(" px"));
    connect(rightW, qOverload<int>(&QSpinBox::valueChanged), this, [](int v) {
      QSettings().setValue(QStringLiteral("ideSideRail/rightWidth"), v);
    });
    form->addRow(QStringLiteral("右侧栏宽"), rightW);
    form->addRow(QString(),
                 tipLabel(QStringLiteral(
                              "侧栏宽：调试页也可拖反汇左右分隔条调宽（会写回此处）。主题：coder_night。"),
                          box));

    auto* theme = tipLabel(CoderNight::themeBrief(), box);
    form->addRow(QStringLiteral("主题"), theme);

    lay->addWidget(box);
    lay->addStretch(1);
    tabs_->addTab(page, QStringLiteral("显示"));
  }

  // —— 高级 / 未接 ——
  {
    auto* page = new QWidget(tabs_);
    auto* lay = new QVBoxLayout(page);
    lay->addWidget(tipLabel(
        QStringLiteral("未接或后置能力（不进顶栏）。双击看说明。真缺口以矩阵为准，勿当队首。"),
        page));
    stubsList_ = new QListWidget(page);
    stubsList_->setToolTip(QStringLiteral("占位项；真缺口以矩阵为准，勿当队首。"));
    lay->addWidget(stubsList_, 1);
    auto* ledger = new QPushButton(QStringLiteral("还有哪些没接上…"), page);
    connect(ledger, &QPushButton::clicked, this, &SettingsModePage::openCapabilityLedgerRequested);
    lay->addWidget(ledger);
    tabs_->addTab(page, QStringLiteral("高级"));
  }

  root->addWidget(tabs_, 1);
}
