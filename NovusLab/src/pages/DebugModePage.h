#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

/** 模式 A：调试子集 + 灰锚（N-29 野心入账，M0 先子集）。 */
class DebugModePage : public QWidget {
  Q_OBJECT
public:
  explicit DebugModePage(QWidget* parent = nullptr);

  void setAttached(bool attached);
  void showDisconnectedReadonly(bool on);

signals:
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);

private:
  QWidget* banner_ = nullptr;
  QListWidget* modules_ = nullptr;
  QListWidget* breakpoints_ = nullptr;
  QPlainTextEdit* disasm_ = nullptr;
  QPlainTextEdit* regs_ = nullptr;
  QLabel* status_ = nullptr;
};
