#include "theme/PseudoCodeHighlighter.h"

#include "theme/CoderNightTheme.h"

#include <QFont>
#include <QRegularExpression>

PseudoCodeHighlighter::PseudoCodeHighlighter(QTextDocument* parent)
    : QSyntaxHighlighter(parent) {
  auto add = [this](const QString& pattern, const QColor& color, bool bold = false) {
    Rule r;
    r.pattern = QRegularExpression(pattern);
    r.format.setForeground(color);
    if (bold) r.format.setFontWeight(QFont::Bold);
    rules_.append(r);
  };

  add(QStringLiteral(
          "\\b(?:if|else|for|while|do|switch|case|break|continue|return|goto|"
          "true|false|null|NULL|nullptr|sizeof|typedef|struct|class|enum|union|"
          "const|static|volatile|unsigned|signed|void|bool|char|short|int|long|"
          "float|double|auto)\\b"),
      CoderNight::keyword(), true);

  add(QStringLiteral(
          "\\b(?:u?int(?:8|16|32|64)|byte|word|dword|qword|undefined\\d*|"
          "xunknown\\d*|BADSPACEBASE|code|unkint\\d*)\\b"),
      CoderNight::fieldCyan());

  {
    Rule r;
    r.pattern = QRegularExpression(QStringLiteral("\\b([A-Za-z_][\\w:]*)\\s*(?=\\()"));
    r.format.setForeground(CoderNight::functionWarm());
    rules_.append(r);
  }

  add(QStringLiteral("\\b0[xX][0-9A-Fa-f]+\\b"), CoderNight::numberBright());
  add(QStringLiteral("\\b\\d+\\b"), CoderNight::numberPurple());
  add(QStringLiteral("\"(?:\\\\.|[^\"\\\\])*\""), CoderNight::stringGreen());
  add(QStringLiteral("'(?:\\\\.|[^'\\\\])'"), CoderNight::stringGreen());
  add(QStringLiteral("^\\s*#.*"), CoderNight::annotationYellow());
  add(QStringLiteral("//[^\\n]*"), CoderNight::stringGreen());

  commentFormat_.setForeground(CoderNight::stringGreen());
  commentStart_ = QRegularExpression(QStringLiteral("/\\*"));
  commentEnd_ = QRegularExpression(QStringLiteral("\\*/"));
}

void PseudoCodeHighlighter::highlightBlock(const QString& text) {
  for (const Rule& r : rules_) {
    auto it = r.pattern.globalMatch(text);
    while (it.hasNext()) {
      const auto m = it.next();
      setFormat(m.capturedStart(), m.capturedLength(), r.format);
    }
  }

  setCurrentBlockState(0);
  int start = 0;
  if (previousBlockState() != 1) {
    const auto m = commentStart_.match(text);
    start = m.hasMatch() ? m.capturedStart() : -1;
  }
  while (start >= 0) {
    const auto end = commentEnd_.match(text, start);
    int commentLen = 0;
    if (!end.hasMatch()) {
      setCurrentBlockState(1);
      commentLen = text.length() - start;
    } else {
      commentLen = end.capturedEnd() - start;
    }
    setFormat(start, commentLen, commentFormat_);
    const auto next = commentStart_.match(text, start + commentLen);
    start = next.hasMatch() ? next.capturedStart() : -1;
  }
}
