#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

/** 模式 A：调试子集；D41 首停反汇+寄存器。 */
class DebugModePage : public QWidget {
  Q_OBJECT
public:
  explicit DebugModePage(QWidget* parent = nullptr);

  void setAttached(bool attached);
  void showDisconnectedReadonly(bool on);
  void setEnterDebugEnabled(bool on);
  void setStoppedSnapshot(const QStringList& disasmLines, const QString& regsText);

signals:
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void enterDebugRequested();

private:
  QWidget* banner_ = nullptr;
  QPushButton* enterDebugBtn_ = nullptr;
  QListWidget* modules_ = nullptr;
  QListWidget* breakpoints_ = nullptr;
  QPlainTextEdit* disasm_ = nullptr;
  QPlainTextEdit* regs_ = nullptr;
  QLabel* status_ = nullptr;
};
