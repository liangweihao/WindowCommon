#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QPushButton;
class QLineEdit;

/** 模式 B：扫描；未附加时横幅（D18）；真扫走 ScanWorkerClient（D49）。 */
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

public slots:
  void setScanRunning(bool running);
  void setResultsStub(const QStringList& rows);

private:
  QWidget* banner_ = nullptr;
  QPushButton* bannerAttach_ = nullptr;
  QLineEdit* valueEdit_ = nullptr;
  QPushButton* scanBtn_ = nullptr;
  QListWidget* results_ = nullptr;
  QListWidget* addressTable_ = nullptr;
  QLabel* status_ = nullptr;
  bool scanRunning_ = false;
};
