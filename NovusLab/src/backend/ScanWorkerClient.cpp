#include "backend/ScanWorkerClient.h"

#include "novus_scan/ExactDwordScanner.h"

#include <QMetaObject>
#include <QtGlobal>

#include <thread>

ScanWorkerClient::ScanWorkerClient(QObject* parent) : QObject(parent) {}

ScanWorkerClient::~ScanWorkerClient() {
  if (scanner_) {
    scanner_->requestCancel();
  }
}

bool ScanWorkerClient::parseDword(const QString& text, quint32* out, QString* error) const {
  const QString t = text.trimmed();
  if (t.isEmpty()) {
    if (error) *error = QStringLiteral("请输入扫描值");
    return false;
  }
  bool ok = false;
  quint32 v = 0;
  if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
    v = t.mid(2).toUInt(&ok, 16);
  } else {
    v = t.toUInt(&ok, 10);
  }
  if (!ok) {
    if (error) *error = QStringLiteral("无法解析为 dword：%1").arg(t);
    return false;
  }
  *out = v;
  return true;
}

void ScanWorkerClient::finishOnUi(bool ok, const QString& error, const QStringList& rows,
                                  quint32 value) {
  busy_.store(false);
  scanner_.reset();
  if (!ok) {
    if (error == QStringLiteral("cancelled")) {
      emit log(QStringLiteral("ScanWorker：已取消（novus_scan）"));
      emit scanFinished(rows);
      return;
    }
    emit scanFailed(error.isEmpty() ? QStringLiteral("扫描失败") : error);
    return;
  }
  emit log(QStringLiteral("ScanWorker：扫描完成（novus_scan）value=%1 hits=%2")
               .arg(value)
               .arg(rows.size()));
  emit scanFinished(rows);
}

void ScanWorkerClient::startExactScan(quint32 pid, const QString& valueText) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  quint32 value = 0;
  QString parseErr;
  if (!parseDword(valueText, &value, &parseErr)) {
    emit scanFailed(parseErr);
    return;
  }

  auto scanner = std::make_shared<novus_scan::ExactDwordScanner>();
  scanner_ = scanner;
  busy_.store(true);
  emit log(QStringLiteral("ScanWorker：开始精确值扫描（novus_scan）pid=%1 value=%2")
               .arg(pid)
               .arg(value));
  emit scanStarted();

  // D40 镜像：非 UI 工人线程；切 A 不 cancel（D16）。
  std::thread([this, pid, value, scanner]() {
    novus_scan::ExactDwordScanRequest req;
    req.pid = pid;
    req.value = value;
    const auto result = scanner->scan(req);

    QStringList rows;
    rows.reserve(static_cast<int>(result.hits.size()));
    for (const auto& hit : result.hits) {
      rows << QStringLiteral("0x%1  = %2")
                  .arg(hit.address, 16, 16, QLatin1Char('0'))
                  .arg(value);
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows, value]() { finishOnUi(ok, err, rows, value); },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::cancel() {
  if (!busy_.load()) {
    return;
  }
  if (scanner_) {
    scanner_->requestCancel();
  }
  emit log(QStringLiteral("ScanWorker：请求取消（novus_scan）"));
}
