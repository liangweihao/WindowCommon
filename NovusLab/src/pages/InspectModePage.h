#pragma once

#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QPushButton;

/** 模式 W：PE / Path / API（WC）。 */
class InspectModePage : public QWidget {
  Q_OBJECT
public:
  explicit InspectModePage(QWidget* parent = nullptr);

  void setPeStubText(const QString& text);

signals:
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void loadPeRequested();

private:
  QPlainTextEdit* peView_ = nullptr;
  QLabel* status_ = nullptr;
};
