#include "theme/CoderNightTheme.h"

#include <QAbstractScrollArea>
#include <QApplication>
#include <QEvent>
#include <QFont>
#include <QFontDatabase>
#include <QGraphicsView>
#include <QPalette>
#include <QRegularExpression>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QWheelEvent>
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

// 寄存器高亮：暗底 + 亮字（语法色当底会糊；字色略抬亮保证暗主题对比）
QColor regRead() { return hex("#8FBF6A"); }
QColor regWrite() { return hex("#FF6B9D"); }
QColor regReadWrite() { return hex("#B39DFF"); }
QColor regChanged() { return hex("#FFC66D"); }
QColor regReadBg() { return hex("#1B2E1F"); }
QColor regWriteBg() { return hex("#3D1224"); }
QColor regReadWriteBg() { return hex("#241C3A"); }
QColor regChangedBg() { return hex("#3D3210"); }

QColor memoryMapProtectFg(const QString& row) {
  if (row.contains(QStringLiteral("RWX")) || row.contains(QStringLiteral("--X")) ||
      row.contains(QStringLiteral("R-X")))
    return jccBlue();
  if (row.contains(QStringLiteral("RW-")) || row.contains(QStringLiteral("RWC")))
    return functionWarm();
  if (row.contains(QStringLiteral("R--"))) return stringGreen();
  return fgDim();
}

void applyMonoFont(QWidget* w, int pointSize) {
  if (!w) return;
  QFont f(QStringLiteral("Cascadia Mono"));
  if (!QFontDatabase().families().contains(QStringLiteral("Cascadia Mono")))
    f = QFont(QStringLiteral("Consolas"));
  f.setPointSize(pointSize > 0 ? pointSize : 12);
  f.setStyleHint(QFont::Monospace);
  w->setFont(f);
}

int loadFontPt(const QString& key, int defaultPt) {
  const int def = defaultPt > 0 ? defaultPt : 11;
  return qBound(8, QSettings().value(key, def).toInt(), 28);
}

void saveFontPt(const QString& key, int pointSize) {
  if (key.isEmpty()) return;
  QSettings().setValue(key, qBound(8, pointSize, 28));
}

namespace {

class CtrlWheelFontZoomFilter : public QObject {
 public:
  QAbstractScrollArea* area = nullptr;
  QString key;
  int pt = 11;
  explicit CtrlWheelFontZoomFilter(QObject* parent = nullptr) : QObject(parent) {}

 protected:
  bool eventFilter(QObject* watched, QEvent* event) override {
    if (!area || !area->viewport() || watched != area->viewport())
      return QObject::eventFilter(watched, event);
    if (event->type() != QEvent::Wheel) return QObject::eventFilter(watched, event);
    const auto* we = static_cast<const QWheelEvent*>(event);
    if (!(we->modifiers() & Qt::ControlModifier)) return QObject::eventFilter(watched, event);
    const int dy = we->angleDelta().y();
    if (dy != 0) {
      pt = qBound(8, pt + (dy > 0 ? 1 : -1), 28);
      applyMonoFont(area, pt);
      saveFontPt(key, pt);
    }
    return true;
  }
};

}  // namespace

void installCtrlWheelFontZoom(QAbstractScrollArea* area, const QString& settingsKey,
                              int defaultPt) {
  if (!area || !area->viewport() || settingsKey.isEmpty()) return;
  const int pt = loadFontPt(settingsKey, defaultPt);
  applyMonoFont(area, pt);
  auto* zoom = new CtrlWheelFontZoomFilter(area);
  zoom->area = area;
  zoom->key = settingsKey;
  zoom->pt = pt;
  area->viewport()->installEventFilter(zoom);
  const QString tip = area->toolTip();
  if (!tip.contains(QStringLiteral("Ctrl+滚轮"))) {
    area->setToolTip(tip.isEmpty()
                         ? QStringLiteral("Ctrl+滚轮：缩放字号（会记住）")
                         : tip + QStringLiteral("\nCtrl+滚轮：缩放字号（会记住）"));
  }
}

qreal loadViewScale(const QString& key, qreal defaultScale) {
  const qreal def = defaultScale > 0.05 ? defaultScale : 1.0;
  const qreal s = QSettings().value(key, def).toDouble();
  return qBound(0.15, s, 8.0);
}

void saveViewScale(const QString& key, qreal scale) {
  if (key.isEmpty()) return;
  QSettings().setValue(key, qBound(0.15, scale, 8.0));
}

void applyViewScale(QGraphicsView* view, qreal scale) {
  if (!view) return;
  const qreal s = qBound(0.15, scale, 8.0);
  view->resetTransform();
  view->scale(s, s);
}

QString tipLabelStyleSheet() {
  // fieldCyan：暗底可读；勿用 palette(mid)=#505050
  return QStringLiteral("color: %1;").arg(fieldCyan().name());
}

void applyTipStyle(QWidget* w) {
  if (!w) return;
  w->setStyleSheet(tipLabelStyleSheet());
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
  // 状态前缀：函/尾/▶/>>/→/◇（四列后指令列通常已无址，首词即助记符）
  while (true) {
    if (s.startsWith(QStringLiteral(">>"))) {
      s = s.mid(2).trimmed();
      continue;
    }
    if (s.startsWith(QStringLiteral("函")) || s.startsWith(QStringLiteral("尾")) ||
        s.startsWith(QStringLiteral("▶")) || s.startsWith(QStringLiteral("→")) ||
        s.startsWith(QStringLiteral("◇"))) {
      s = s.mid(1).trimmed();
      continue;
    }
    break;
  }
  if (s.startsWith(QLatin1Char(';'))) return stringGreen();
  const QRegularExpression ws(QStringLiteral("\\s+"));
  const QString first = s.section(ws, 0, 0);
  QString mnemSrc = s;
  // 兼容旧整行「ADDR  insn」：首 token 像地址才跳过；已剥址时首词就是助记符
  if (!first.isEmpty()) {
    QString t = first;
    if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) t = t.mid(2);
    bool ok = false;
    const quint64 lead = t.toULongLong(&ok, 16);
    Q_UNUSED(lead);
    if (ok && t.size() >= 4 && t.size() <= 16) mnemSrc = s.section(ws, 1);
  }
  QString mnem = mnemSrc.section(QRegularExpression(QStringLiteral("[\\s,]")), 0, 0).toLower();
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
