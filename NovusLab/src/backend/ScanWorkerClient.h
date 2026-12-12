#pragma once

#include <QObject>
#include <QStringList>

#include <atomic>
#include <memory>

namespace novus_scan {
class ExactDwordScanner;
}

/** D49 / 61A：同进程工人线程调 novus_scan；协议形 API 对齐 backend-v0 scanExact/cancel。 */
class ScanWorkerClient : public QObject {
  Q_OBJECT
public:
  explicit ScanWorkerClient(QObject* parent = nullptr);
  ~ScanWorkerClient() override;

  bool isBusy() const { return busy_.load(); }

public slots:
  void startExactScan(quint32 pid, const QString& valueText);
  void cancel();

signals:
  void scanStarted();
  void scanFinished(const QStringList& rows);
  void scanFailed(const QString& reason);
  void log(const QString& line);

private:
  bool parseDword(const QString& text, quint32* out, QString* error) const;
  void finishOnUi(bool ok, const QString& error, const QStringList& rows, quint32 value);

  std::atomic<bool> busy_{false};
  std::shared_ptr<novus_scan::ExactDwordScanner> scanner_;
};
