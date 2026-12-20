#pragma once

#include <QRegularExpression>
#include <QSyntaxHighlighter>
#include <QTextCharFormat>
#include <QVector>

/** Dump 工作台：coder_night 令牌着色（址 / hex / ASCII / 旁注）。 */
class DumpHighlighter : public QSyntaxHighlighter {
  Q_OBJECT
 public:
  explicit DumpHighlighter(QTextDocument* parent = nullptr);

 protected:
  void highlightBlock(const QString& text) override;

 private:
  struct Rule {
    QRegularExpression pattern;
    QTextCharFormat format;
  };
  QVector<Rule> rules_;
};
