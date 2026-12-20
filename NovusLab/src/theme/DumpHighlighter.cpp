#include "theme/DumpHighlighter.h"

#include "theme/CoderNightTheme.h"

DumpHighlighter::DumpHighlighter(QTextDocument* parent) : QSyntaxHighlighter(parent) {
  auto add = [this](const QString& pat, const QColor& fg, bool bold = false) {
    Rule r;
    r.pattern = QRegularExpression(pat);
    r.format.setForeground(fg);
    if (bold) r.format.setFontWeight(QFont::Bold);
    rules_.push_back(r);
  };

  // 注释 / 旁注头
  add(QStringLiteral("^\\s*;.*"), CoderNight::annotationYellow());
  // 行首地址（16 位 hex，无 0x）
  add(QStringLiteral("^[0-9A-Fa-f]{8,16}(?=\\s)"), CoderNight::fieldCyan(), true);
  // ASCII 窗 |....|
  add(QStringLiteral("\\|[^\\|\\n]*\\|"), CoderNight::stringGreen());
  // 0x… 立即数（dd 行等）
  add(QStringLiteral("\\b0[xX][0-9A-Fa-f]+\\b"), CoderNight::numberBright());
  // dd / f32 标签
  add(QStringLiteral("^\\s*(dd|f32)\\b"), CoderNight::keyword());
}

void DumpHighlighter::highlightBlock(const QString& text) {
  for (const Rule& r : rules_) {
    auto it = r.pattern.globalMatch(text);
    while (it.hasNext()) {
      const auto m = it.next();
      setFormat(m.capturedStart(), m.capturedLength(), r.format);
    }
  }
}
