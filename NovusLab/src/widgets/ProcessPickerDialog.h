#pragma once

#include "platform/ProcessAnchor.h"

#include <QDialog>

class QLineEdit;
class QTableWidget;

/** 选择要附加的进程（锚定；非 Titan 调试）。 */
class ProcessPickerDialog : public QDialog {
  Q_OBJECT
public:
  explicit ProcessPickerDialog(QWidget* parent = nullptr);

  bool hasSelection() const { return selected_.pid != 0; }
  ProcessAnchorInfo selected() const { return selected_; }

private slots:
  void refresh();
  void acceptCurrent();

private:
  void applyFilter();

  QLineEdit* filterEdit_ = nullptr;
  QTableWidget* table_ = nullptr;
  ProcessAnchorInfo selected_;
};
