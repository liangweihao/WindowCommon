#pragma once

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QVector>

/** 伪代码窗：coder_night 令牌着色（C/Ghidra 草稿）。 */
class PseudoCodeHighlighter : public QSyntaxHighlighter {
  Q_OBJECT
 public:
  explicit PseudoCodeHighlighter(QTextDocument* parent = nullptr);

 protected:
  void highlightBlock(const QString& text) override;

 private:
  struct Rule {
    QRegularExpression pattern;
    QTextCharFormat format;
  };
  QVector<Rule> rules_;
  QTextCharFormat commentFormat_;
  QRegularExpression commentStart_;
  QRegularExpression commentEnd_;
};
