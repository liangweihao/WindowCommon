#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QPushButton;
class QLineEdit;

/** 模式 B：扫描 + 地址表（D49 扫 / D52 表）。 */
class ScanModePage : public QWidget {
  Q_OBJECT
public:
  explicit ScanModePage(QWidget* parent = nullptr);

  void setAttached(bool attached);

signals:
  void attachRequested();
  void startScanRequested(const QString& valueText);
  void cancelScanRequested();
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void addResultToTableRequested(quint64 address, quint32 value);
  void tableSetValueRequested(int index, quint32 value);
  void tableFreezeRequested(int index, bool frozen);
  void tableRemoveRequested(int index);

public slots:
  void setScanRunning(bool running);
  void setResultsStub(const QStringList& rows);
  void setAddressTableRows(const QStringList& displayRows);

private:
  bool parseResultLine(const QString& line, quint64* address, quint32* value) const;

  QWidget* banner_ = nullptr;
  QPushButton* bannerAttach_ = nullptr;
  QLineEdit* valueEdit_ = nullptr;
  QPushButton* scanBtn_ = nullptr;
  QListWidget* results_ = nullptr;
  QListWidget* addressTable_ = nullptr;
  QLineEdit* tableValueEdit_ = nullptr;
  QPushButton* tableWriteBtn_ = nullptr;
  QPushButton* tableFreezeBtn_ = nullptr;
  QPushButton* tableRemoveBtn_ = nullptr;
  QLabel* status_ = nullptr;
  bool scanRunning_ = false;
};
