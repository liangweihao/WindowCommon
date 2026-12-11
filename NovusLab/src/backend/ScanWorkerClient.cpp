#include "backend/ScanWorkerClient.h"

#include <QTimer>

ScanWorkerClient::ScanWorkerClient(QObject* parent) : QObject(parent) {}

void ScanWorkerClient::startExactScanStub(const QString& valueText) {
  if (busy_) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (valueText.trimmed().isEmpty()) {
    emit scanFailed(QStringLiteral("请输入扫描值"));
    return;
  }
  busy_ = true;
  emit log(QStringLiteral("ScanWorker：开始精确值扫描（桩）value=%1").arg(valueText));
  emit scanStarted();

  // 模拟外进程耗时；切到 A 时此 QTimer 仍跑 = D16 行为预演。
  QTimer::singleShot(1200, this, [this, valueText]() {
    busy_ = false;
    const QStringList rows = {
        QStringLiteral("0x7FF6A0001234  = %1").arg(valueText),
        QStringLiteral("0x7FF6A0005678  = %1").arg(valueText),
        QStringLiteral("0x0000000140001000 = %1").arg(valueText),
    };
    emit log(QStringLiteral("ScanWorker：扫描完成（桩）%1 hits").arg(rows.size()));
    emit scanFinished(rows);
  });
}

void ScanWorkerClient::cancelStub() {
  busy_ = false;
  emit log(QStringLiteral("ScanWorker：取消（桩）"));
}
