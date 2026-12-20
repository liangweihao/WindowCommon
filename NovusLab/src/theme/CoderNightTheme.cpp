#include "theme/CoderNightTheme.h"

#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QPalette>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleFactory>
#include <QWidget>

namespace CoderNight {
namespace {

QColor hex(const char* s) { return QColor(QString::fromLatin1(s)); }

QString embeddedStyleSheet() {
  // 壳：暖黑底 + 面板灰；选区/链接对齐 NovusDbg coder_night
  return QStringLiteral(
      "QWidget {"
      "  background-color: #313335;"
      "  color: #E6EBF2;"
      "  selection-background-color: #214283;"
      "  selection-color: #FFFFFF;"
      "}"
      "QMainWindow, QDialog, QMenuBar, QStatusBar, QToolBar {"
      "  background-color: #313335;"
      "  color: #E6EBF2;"
      "}"
      "QMenuBar::item:selected, QMenu::item:selected {"
      "  background-color: #214283;"
      "}"
      "QMenu {"
      "  background-color: #333333;"
      "  border: 1px solid #505050;"
      "}"
      "QTabWidget::pane {"
      "  border: 1px solid #505050;"
      "  background-color: #313335;"
      "}"
      "QTabBar::tab {"
      "  background-color: #323232;"
      "  color: #E6EBF2;"
      "  padding: 6px 12px;"
      "  border: 1px solid #505050;"
      "}"
      "QTabBar::tab:selected {"
      "  background-color: #1E1E1A;"
      "  color: #FFFFFF;"
      "}"
      "QListWidget, QTreeWidget, QTableWidget, QPlainTextEdit, QTextEdit, QLineEdit,"
      "QAbstractItemView {"
      "  background-color: #1E1E1A;"
      "  color: #E6EBF2;"
      "  border: 1px solid #505050;"
      "  alternate-background-color: #323232;"
      "}"
      "QHeaderView::section {"
      "  background-color: #333333;"
      "  color: #E6EBF2;"
      "  border: 1px solid #505050;"
      "  padding: 4px;"
      "}"
      "QPushButton, QToolButton, QComboBox, QDialogButtonBox QPushButton {"
      "  background-color: #323232;"
      "  color: #E6EBF2;"
      "  border: 1px solid #505050;"
      "  padding: 4px 10px;"
      "}"
      "QPushButton:hover, QToolButton:hover, QComboBox:hover,"
      "QDialogButtonBox QPushButton:hover {"
      "  background-color: #3A3C3E;"
      "}"
      "QPushButton:pressed, QToolButton:pressed,"
      "QDialogButtonBox QPushButton:pressed {"
      "  background-color: #214283;"
      "}"
      "QPushButton:checked, QToolButton:checked {"
      "  background-color: #214283;"
      "  color: #FFFFFF;"
      "}"
      "QPushButton:disabled, QToolButton:disabled, QComboBox:disabled,"
      "QLineEdit:disabled, QDialogButtonBox QPushButton:disabled {"
      "  color: #6C6C6C;"
      "  background-color: #2A2A2A;"
      "  border: 1px solid #404040;"
      "}"
      "QMenu::item:disabled { color: #6C6C6C; }"
      "QCheckBox:disabled, QRadioButton:disabled { color: #6C6C6C; }"
      "QScrollBar:vertical, QScrollBar:horizontal {"
      "  background: #313335;"
      "  border: none;"
      "}"
      "QScrollBar::handle:vertical, QScrollBar::handle:horizontal {"
      "  background: #505050;"
      "  border-radius: 3px;"
      "  min-height: 24px;"
      "  min-width: 24px;"
      "}"
      "QSplitter::handle {"
      "  background-color: #505050;"
      "}"
      "QToolTip {"
      "  background-color: #333333;"
      "  color: #E6EBF2;"
      "  border: 1px solid #505050;"
      "}"
      "QGroupBox {"
      "  border: 1px solid #505050;"
      "  margin-top: 8px;"
      "  color: #E6EBF2;"
      "}"
      "QLabel { background: transparent; }"
      "QCheckBox, QRadioButton { background: transparent; color: #E6EBF2; }");
}

}  // namespace

QColor editorBg() { return hex("#1E1E1A"); }
QColor panelBg() { return hex("#313335"); }
QColor floatBg() { return hex("#333333"); }
QColor rowBg() { return hex("#323232"); }
QColor border() { return hex("#505050"); }
QColor fg() { return hex("#E6EBF2"); }       // 暗底上抬亮，避免浅灰贴灰底看不清
QColor fgDim() { return hex("#A8B0BA"); }
QColor disabled() { return hex("#7A7A7A"); }

QColor selectionBg() { return hex("#214283"); }
QColor cipBg() { return hex("#2D6099"); }
QColor cipFg() { return hex("#FFFFFF"); }
QColor breakpointBg() { return hex("#3A2323"); }
QColor focusBg() { return hex("#214283"); }

QColor keyword() { return hex("#CC7832"); }
QColor stringGreen() { return hex("#6A8759"); }
QColor numberPurple() { return hex("#9077FC"); }
QColor numberBright() { return hex("#D2A8FF"); }
QColor functionWarm() { return hex("#FFC66D"); }
QColor parameterGold() { return hex("#FFD700"); }
QColor fieldCyan() { return hex("#58C5E7"); }
QColor retPink() { return hex("#F4005D"); }
QColor jccBlue() { return hex("#407CFD"); }
QColor jmpBlue() { return hex("#2B63FD"); }
QColor annotationYellow() { return hex("#E2DC35"); }
QColor dimAddr() { return hex("#A0A0A0"); }
QColor dimNop() { return hex("#9A9A9A"); }
QColor separator() { return hex("#A8B0BA"); }

QColor regRead() { return hex("#6A8759"); }
QColor regWrite() { return hex("#F4005D"); }
QColor regReadWrite() { return hex("#9077FC"); }
QColor regChanged() { return hex("#FFC66D"); }

void applyMonoFont(QWidget* w, int pointSize) {
  if (!w) return;
  QFont f(QStringLiteral("Cascadia Mono"));
  if (!QFontDatabase().families().contains(QStringLiteral("Cascadia Mono")))
    f = QFont(QStringLiteral("Consolas"));
  f.setPointSize(pointSize > 0 ? pointSize : 12);
  f.setStyleHint(QFont::Monospace);
  w->setFont(f);
}

void applyToApplication(QApplication* app) {
  if (!app) return;
  if (QStyle* fusion = QStyleFactory::create(QStringLiteral("Fusion")))
    app->setStyle(fusion);

  QPalette pal;
  const QColor bg = panelBg();
  const QColor base = editorBg();
  const QColor text = fg();
  const QColor mid = border();
  const QColor dim = fgDim();
  const QColor dis = disabled();
  const QColor sel = selectionBg();

  pal.setColor(QPalette::Window, bg);
  pal.setColor(QPalette::WindowText, text);
  pal.setColor(QPalette::Base, base);
  pal.setColor(QPalette::AlternateBase, rowBg());
  pal.setColor(QPalette::Text, text);
  pal.setColor(QPalette::Button, rowBg());
  pal.setColor(QPalette::ButtonText, text);
  pal.setColor(QPalette::ToolTipBase, floatBg());
  pal.setColor(QPalette::ToolTipText, text);
  pal.setColor(QPalette::BrightText, cipFg());
  pal.setColor(QPalette::Highlight, sel);
  pal.setColor(QPalette::HighlightedText, cipFg());
  pal.setColor(QPalette::Link, jccBlue());
  pal.setColor(QPalette::LinkVisited, jmpBlue());
  pal.setColor(QPalette::Mid, mid);
  pal.setColor(QPalette::Dark, hex("#111111"));
  pal.setColor(QPalette::Light, floatBg());
  pal.setColor(QPalette::PlaceholderText, dim);

  pal.setColor(QPalette::Disabled, QPalette::WindowText, dis);
  pal.setColor(QPalette::Disabled, QPalette::Text, dis);
  pal.setColor(QPalette::Disabled, QPalette::ButtonText, dis);
  pal.setColor(QPalette::Disabled, QPalette::Highlight, mid);
  pal.setColor(QPalette::Disabled, QPalette::HighlightedText, dis);

  app->setPalette(pal);

  QFont ui(QStringLiteral("Microsoft YaHei UI"));
  ui.setPointSize(9);
  app->setFont(ui);

  app->setStyleSheet(embeddedStyleSheet());
}

QColor mnemonicColorForDisasmLine(const QString& displayLine) {
  QString s = displayLine.trimmed();
  while (s.startsWith(QStringLiteral("函")) || s.startsWith(QStringLiteral("▶")) ||
         s.startsWith(QStringLiteral("→")) || s.startsWith(QStringLiteral("◇"))) {
    s = s.mid(1).trimmed();
  }
  if (s.startsWith(QLatin1Char(';'))) return stringGreen();
  // 跳过地址 token
  const QString afterAddr = s.section(QRegularExpression(QStringLiteral("\\s+")), 1);
  QString mnem = afterAddr.section(QRegularExpression(QStringLiteral("[\\s,]")), 0, 0).toLower();
  if (mnem.isEmpty()) return fg();
  if (mnem == QStringLiteral("db") || mnem == QStringLiteral("???") || mnem == QStringLiteral("??"))
    return annotationYellow();
  if (mnem == QStringLiteral("nop") || mnem == QStringLiteral("int3") || mnem == QStringLiteral("int"))
    return dimNop();
  if (mnem == QStringLiteral("ret") || mnem == QStringLiteral("retn") || mnem == QStringLiteral("retf"))
    return retPink();
  if (mnem == QStringLiteral("call")) return functionWarm();
  if (mnem == QStringLiteral("push") || mnem == QStringLiteral("pop") ||
      mnem == QStringLiteral("pushfq") || mnem == QStringLiteral("popfq") ||
      mnem == QStringLiteral("pushad") || mnem == QStringLiteral("popad"))
    return parameterGold();
  if (mnem == QStringLiteral("jmp") || mnem == QStringLiteral("jmpq")) return jmpBlue();
  if (mnem.startsWith(QLatin1Char('j'))) return jccBlue();  // je/jne/ja/…
  if (mnem == QStringLiteral("lea") || mnem == QStringLiteral("mov") || mnem == QStringLiteral("movzx") ||
      mnem == QStringLiteral("movsx") || mnem == QStringLiteral("movsxd") ||
      mnem == QStringLiteral("add") || mnem == QStringLiteral("sub") || mnem == QStringLiteral("xor") ||
      mnem == QStringLiteral("and") || mnem == QStringLiteral("or") || mnem == QStringLiteral("cmp") ||
      mnem == QStringLiteral("test") || mnem == QStringLiteral("inc") || mnem == QStringLiteral("dec") ||
      mnem == QStringLiteral("shl") || mnem == QStringLiteral("shr") || mnem == QStringLiteral("sal") ||
      mnem == QStringLiteral("sar") || mnem == QStringLiteral("imul") || mnem == QStringLiteral("mul") ||
      mnem == QStringLiteral("div") || mnem == QStringLiteral("idiv") || mnem == QStringLiteral("not") ||
      mnem == QStringLiteral("neg") || mnem == QStringLiteral("xchg") || mnem == QStringLiteral("cmov"))
    return keyword();
  return annotationYellow();  // 未分类点缀
}

QString themeBrief() {
  return QStringLiteral(
      "coder_night（与 NovusDbg 同令牌）\n"
      "底 #1E1E1A · 壳 #313335 · 字 #E6EBF2（抬亮对比）\n"
      "CIP #2D6099 · 选区 #214283 · 断点底 #3A2323\n"
      "mov橙 · call暖 · ret粉 · jcc蓝 · push金 · 寄存器青");
}

}  // namespace CoderNight
