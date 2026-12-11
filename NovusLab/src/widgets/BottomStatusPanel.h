#pragma once

#include <QWidget>

class QPlainTextEdit;
class QLabel;

class BottomStatusPanel : public QWidget {
  Q_OBJECT
public:
  explicit BottomStatusPanel(QWidget* parent = nullptr);

public slots:
  void appendLog(const QString& line);
  void setProblem(const QString& text);
  void setTaskStatus(const QString& text);

private:
  QPlainTextEdit* log_ = nullptr;
  QLabel* problem_ = nullptr;
  QLabel* task_ = nullptr;
};
