#pragma once

#include <QObject>
#include <QStringList>

/** 20B · P3：外进程扫描 worker 客户端（当前为可演示的异步桩）。 */
class ScanWorkerClient : public QObject {
  Q_OBJECT
public:
  explicit ScanWorkerClient(QObject* parent = nullptr);

  bool isBusy() const { return busy_; }

public slots:
  void startExactScanStub(const QString& valueText);
  void cancelStub();

signals:
  void scanStarted();
  void scanFinished(const QStringList& rows);
  void scanFailed(const QString& reason);
  void log(const QString& line);

private:
  bool busy_ = false;
};
