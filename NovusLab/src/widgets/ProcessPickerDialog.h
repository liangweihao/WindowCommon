#pragma once

#include "platform/ProcessAnchor.h"

#include <QDialog>

class QTableWidget;

/** D33/35A：选择要锚定的进程。 */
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
  QTableWidget* table_ = nullptr;
  ProcessAnchorInfo selected_;
};
