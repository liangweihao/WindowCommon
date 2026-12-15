#include "backend/ScanWorkerClient.h"

#include "novus_scan/AobScan.h"
#include "novus_scan/ExactDwordScanner.h"
#include "novus_scan/PointerScan.h"
#include "novus_scan/StringScan.h"
#include "novus_scan/ThinAa.h"

#include <QMetaObject>
#include <QtGlobal>

#include <cstring>
#include <thread>
#include <vector>

ScanWorkerClient::ScanWorkerClient(QObject* parent) : QObject(parent) {}

ScanWorkerClient::~ScanWorkerClient() {
  if (scanner_) {
    scanner_->requestCancel();
  }
}

novus_scan::ScanWidth ScanWorkerClient::widthFromIndex(int widthIndex) const {
  switch (widthIndex) {
    case 0:
      return novus_scan::ScanWidth::U8;
    case 1:
      return novus_scan::ScanWidth::U16;
    case 3:
      return novus_scan::ScanWidth::U64;
    case 4:
      return novus_scan::ScanWidth::F32;
    case 5:
      return novus_scan::ScanWidth::F64;
    case 2:
    default:
      return novus_scan::ScanWidth::U32;
  }
}

bool ScanWorkerClient::parseValue(const QString& text, int widthIndex, quint64* out,
                                  QString* error) const {
  const QString t = text.trimmed();
  if (t.isEmpty()) {
    if (error) *error = QStringLiteral("请输入扫描值");
    return false;
  }
  if (widthIndex == 4) {
    bool ok = false;
    const float f = t.toFloat(&ok);
    if (!ok) {
      if (error) *error = QStringLiteral("无法解析浮点：%1").arg(t);
      return false;
    }
    std::uint32_t bits = 0;
    std::memcpy(&bits, &f, sizeof(bits));
    *out = bits;
    return true;
  }
  if (widthIndex == 5) {
    bool ok = false;
    const double d = t.toDouble(&ok);
    if (!ok) {
      if (error) *error = QStringLiteral("无法解析 Double：%1").arg(t);
      return false;
    }
    std::uint64_t bits = 0;
    std::memcpy(&bits, &d, sizeof(bits));
    *out = bits;
    return true;
  }
  bool ok = false;
  quint64 v = 0;
  if (t.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) {
    v = t.mid(2).toULongLong(&ok, 16);
  } else {
    v = t.toULongLong(&ok, 10);
  }
  if (!ok) {
    if (error) *error = QStringLiteral("无法解析数值：%1").arg(t);
    return false;
  }
  const auto w = widthFromIndex(widthIndex);
  const quint64 mask = novus_scan::maskForWidth(w);
  if (v > mask) {
    if (error) *error = QStringLiteral("数值超出当前宽度");
    return false;
  }
  *out = v & mask;
  return true;
}

bool ScanWorkerClient::parseBetween(const QString& text, int widthIndex, quint64* lo, quint64* hi,
                                    QString* error) const {
  QString t = text.trimmed();
  t.replace(QLatin1Char(' '), QString());
  int sep = t.indexOf(QStringLiteral(".."));
  int sepLen = 2;
  if (sep < 0) {
    sep = t.indexOf(QLatin1Char('-'));
    sepLen = 1;
    // 允许负浮点区间：找第二个 '-'（首字符可为负号）
    if (sep == 0 && widthIndex == 4) {
      sep = t.indexOf(QLatin1Char('-'), 1);
    }
  }
  if (sep <= 0 || sep + sepLen >= t.size()) {
    if (error) *error = QStringLiteral("区间格式：lo..hi 或 lo-hi（例 10..20）");
    return false;
  }
  const QString a = t.left(sep);
  const QString b = t.mid(sep + sepLen);
  if (!parseValue(a, widthIndex, lo, error)) return false;
  if (!parseValue(b, widthIndex, hi, error)) return false;
  return true;
}

QString ScanWorkerClient::formatHitValue(quint64 rawBits, int widthIndex) const {
  if (widthIndex == 4) {
    float f = 0.f;
    const std::uint32_t u = static_cast<std::uint32_t>(rawBits & 0xFFFFFFFFu);
    std::memcpy(&f, &u, sizeof(f));
    return QString::number(f, 'g', 8);
  }
  if (widthIndex == 5) {
    double d = 0.0;
    std::memcpy(&d, &rawBits, sizeof(d));
    return QString::number(d, 'g', 16);
  }
  return QString::number(rawBits);
}

void ScanWorkerClient::clearHits() {
  lastHits_.clear();
  lastValues_.clear();
  lastScanKind_ = QStringLiteral("clear");
  lastAobModule_.clear();
  emit hitsChanged(false);
  emit log(QStringLiteral("ScanWorker：已清空 hits（脱离/换程）"));
}

void ScanWorkerClient::finishOnUi(bool ok, const QString& error, const QStringList& rows,
                                  const QVector<quint64>& newHits,
                                  const QVector<quint64>& newValues, bool updateHits) {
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
  if (updateHits) {
    lastHits_ = newHits;
    lastValues_ = newValues;
    emit hitsChanged(!lastHits_.isEmpty());
  }
  emit log(QStringLiteral("ScanWorker：扫描完成 hits=%1").arg(rows.size()));
  emit scanFinished(rows);
}

void ScanWorkerClient::startExactScan(quint32 pid, const QString& valueText, int widthIndex,
                                      int firstMode, bool floatRounded, int floatDigits) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  const bool unknown = (firstMode == 1);
  const bool between = (firstMode == 2);
  const bool bigger = (firstMode == 3);
  const bool smaller = (firstMode == 4);
  quint64 value = 0;
  quint64 valueHi = 0;
  if (unknown) {
    // ok empty
  } else if (between) {
    QString parseErr;
    if (!parseBetween(valueText, widthIndex, &value, &valueHi, &parseErr)) {
      emit scanFailed(parseErr);
      return;
    }
  } else {
    QString parseErr;
    if (!parseValue(valueText, widthIndex, &value, &parseErr)) {
      emit scanFailed(parseErr);
      return;
    }
  }

  lastHits_.clear();
  lastValues_.clear();
  lastWidthIndex_ = widthIndex;
  emit hitsChanged(false);

  auto scanner = std::make_shared<novus_scan::ExactDwordScanner>();
  scanner_ = scanner;
  busy_.store(true);
  lastScanKind_ = QStringLiteral("exact");
  const auto width = widthFromIndex(widthIndex);
  if (unknown) {
    emit log(QStringLiteral("ScanWorker：未知初始首扫 pid=%1 width=%2（对齐步进·截断）")
                 .arg(pid)
                 .arg(static_cast<int>(novus_scan::scanWidthBytes(width))));
  } else if (between) {
    emit log(QStringLiteral("ScanWorker：区间首扫 pid=%1 lo=%2 hi=%3 widthIdx=%4")
                 .arg(pid)
                 .arg(formatHitValue(value, widthIndex))
                 .arg(formatHitValue(valueHi, widthIndex))
                 .arg(widthIndex));
  } else if (bigger) {
    emit log(QStringLiteral("ScanWorker：大于首扫 pid=%1 value=%2 widthIdx=%3")
                 .arg(pid)
                 .arg(formatHitValue(value, widthIndex))
                 .arg(widthIndex));
  } else if (smaller) {
    emit log(QStringLiteral("ScanWorker：小于首扫 pid=%1 value=%2 widthIdx=%3")
                 .arg(pid)
                 .arg(formatHitValue(value, widthIndex))
                 .arg(widthIndex));
  } else {
    emit log(QStringLiteral("ScanWorker：精确值首扫 pid=%1 value=%2 widthIdx=%3")
                 .arg(pid)
                 .arg(formatHitValue(value, widthIndex))
                 .arg(widthIndex));
  }
  emit scanStarted();

  const int widthIdxCopy = widthIndex;
  const bool useRound = floatRounded && (widthIndex == 4 || widthIndex == 5);
  const int digits = (floatDigits >= 1 && floatDigits <= 12) ? floatDigits : 0;
  if (useRound) {
    emit log(digits > 0
                 ? QStringLiteral("ScanWorker：Float 位数窗 digits=%1（rel=1e-%1）").arg(digits)
                 : QStringLiteral("ScanWorker：Float 舍入（相对≈1e-4）开启"));
  }
  std::thread([this, pid, value, valueHi, width, unknown, between, bigger, smaller, scanner,
               widthIdxCopy, useRound, digits]() {
    novus_scan::ExactDwordScanRequest req;
    req.pid = pid;
    req.value = value;
    req.valueHi = valueHi;
    req.width = width;
    req.floatRounded = useRound;
    req.floatDigits = digits;
    if (unknown) {
      req.firstMode = novus_scan::FirstMode::UnknownInitial;
    } else if (between) {
      req.firstMode = novus_scan::FirstMode::Between;
    } else if (bigger) {
      req.firstMode = novus_scan::FirstMode::BiggerThan;
    } else if (smaller) {
      req.firstMode = novus_scan::FirstMode::SmallerThan;
    } else {
      req.firstMode = novus_scan::FirstMode::Exact;
    }
    req.maxHits = unknown ? 8192 : 4096;
    const auto result = scanner->scan(req);

    QStringList rows;
    QVector<quint64> hits;
    QVector<quint64> vals;
    rows.reserve(static_cast<int>(result.hits.size()) + (result.truncated ? 1 : 0));
    if (result.truncated) {
      rows << QStringLiteral("（已截断至 %1 命中 · 子集；请用再次扫描收敛）")
                  .arg(result.hits.size());
    }
    for (const auto& hit : result.hits) {
      hits.push_back(hit.address);
      vals.push_back(hit.value);
      rows << QStringLiteral("0x%1  = %2")
                  .arg(hit.address, 16, 16, QLatin1Char('0'))
                  .arg(formatHitValue(hit.value, widthIdxCopy));
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows, hits, vals]() {
          finishOnUi(ok, err, rows, hits, vals, /*updateHits=*/true);
        },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::startNextScan(quint32 pid, const QString& valueText, int widthIndex,
                                     int nextMode, bool floatRounded, int floatDigits) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  if (lastHits_.isEmpty() || lastHits_.size() != lastValues_.size()) {
    emit scanFailed(QStringLiteral("无上次 hits，请先「开始扫描」"));
    return;
  }

  auto mode = novus_scan::NextMode::Exact;
  if (nextMode == 1) mode = novus_scan::NextMode::Changed;
  else if (nextMode == 2) mode = novus_scan::NextMode::Unchanged;
  else if (nextMode == 3) mode = novus_scan::NextMode::Increased;
  else if (nextMode == 4) mode = novus_scan::NextMode::Decreased;
  else if (nextMode == 5) mode = novus_scan::NextMode::Between;
  else if (nextMode == 6) mode = novus_scan::NextMode::BiggerThan;
  else if (nextMode == 7) mode = novus_scan::NextMode::SmallerThan;
  else if (nextMode == 8) mode = novus_scan::NextMode::IncreasedBy;
  else if (nextMode == 9) mode = novus_scan::NextMode::DecreasedBy;
  else if (nextMode == 10) mode = novus_scan::NextMode::IncreasedByPercent;
  else if (nextMode == 11) mode = novus_scan::NextMode::DecreasedByPercent;

  if (widthIndex < 0) widthIndex = lastWidthIndex_;
  if (mode != novus_scan::NextMode::Exact && mode != novus_scan::NextMode::Between &&
      mode != novus_scan::NextMode::BiggerThan && mode != novus_scan::NextMode::SmallerThan &&
      mode != novus_scan::NextMode::IncreasedBy && mode != novus_scan::NextMode::DecreasedBy &&
      mode != novus_scan::NextMode::IncreasedByPercent &&
      mode != novus_scan::NextMode::DecreasedByPercent)
    widthIndex = lastWidthIndex_;

  quint64 value = 0;
  quint64 valueHi = 0;
  if (mode == novus_scan::NextMode::IncreasedByPercent ||
      mode == novus_scan::NextMode::DecreasedByPercent) {
    // 百分数恒按 float 解析，写入 needle 位
    QString parseErr;
    if (!parseValue(valueText, /*widthIndex=*/4, &value, &parseErr)) {
      emit scanFailed(parseErr.isEmpty() ? QStringLiteral("请输入百分数，如 10") : parseErr);
      return;
    }
  } else if (mode == novus_scan::NextMode::Exact || mode == novus_scan::NextMode::BiggerThan ||
             mode == novus_scan::NextMode::SmallerThan ||
             mode == novus_scan::NextMode::IncreasedBy ||
             mode == novus_scan::NextMode::DecreasedBy) {
    QString parseErr;
    if (!parseValue(valueText, widthIndex, &value, &parseErr)) {
      emit scanFailed(parseErr);
      return;
    }
  } else if (mode == novus_scan::NextMode::Between) {
    QString parseErr;
    if (!parseBetween(valueText, widthIndex, &value, &valueHi, &parseErr)) {
      emit scanFailed(parseErr);
      return;
    }
  }

  auto scanner = std::make_shared<novus_scan::ExactDwordScanner>();
  scanner_ = scanner;
  busy_.store(true);
  lastScanKind_ = QStringLiteral("next");
  const QVector<quint64> previousAddrs = lastHits_;
  const QVector<quint64> previousVals = lastValues_;
  const auto width = widthFromIndex(widthIndex);
  lastWidthIndex_ = widthIndex;

  const char* modeName = "exact";
  if (mode == novus_scan::NextMode::Changed) modeName = "changed";
  else if (mode == novus_scan::NextMode::Unchanged) modeName = "unchanged";
  else if (mode == novus_scan::NextMode::Increased) modeName = "increased";
  else if (mode == novus_scan::NextMode::Decreased) modeName = "decreased";
  else if (mode == novus_scan::NextMode::Between) modeName = "between";
  else if (mode == novus_scan::NextMode::BiggerThan) modeName = "bigger";
  else if (mode == novus_scan::NextMode::SmallerThan) modeName = "smaller";
  else if (mode == novus_scan::NextMode::IncreasedBy) modeName = "increasedBy";
  else if (mode == novus_scan::NextMode::DecreasedBy) modeName = "decreasedBy";
  else if (mode == novus_scan::NextMode::IncreasedByPercent) modeName = "increasedBy%";
  else if (mode == novus_scan::NextMode::DecreasedByPercent) modeName = "decreasedBy%";

  emit log(QStringLiteral("ScanWorker：再次扫描（%1）pid=%2 prevHits=%3")
               .arg(QString::fromUtf8(modeName))
               .arg(pid)
               .arg(previousAddrs.size()));
  emit scanStarted();

  const int widthIdxCopy = widthIndex;
  const bool useRound = floatRounded && (widthIndex == 4 || widthIndex == 5);
  const int digits = (floatDigits >= 1 && floatDigits <= 12) ? floatDigits : 0;
  if (useRound) {
    emit log(digits > 0
                 ? QStringLiteral("ScanWorker：再次 · Float 位数窗 digits=%1").arg(digits)
                 : QStringLiteral("ScanWorker：再次 · Float 舍入开启"));
  }
  std::thread([this, pid, value, valueHi, width, mode, scanner, previousAddrs, previousVals,
               widthIdxCopy, useRound, digits]() {
    std::vector<novus_scan::PrevHit> prev;
    prev.reserve(static_cast<size_t>(previousAddrs.size()));
    for (int i = 0; i < previousAddrs.size(); ++i) {
      prev.emplace_back(previousAddrs[i], previousVals[i]);
    }

    const auto result =
        scanner->nextFilter(pid, value, width, mode, prev, 4096, valueHi, useRound, digits);

    QStringList rows;
    QVector<quint64> hits;
    QVector<quint64> vals;
    rows.reserve(static_cast<int>(result.hits.size()));
    for (const auto& hit : result.hits) {
      hits.push_back(hit.address);
      vals.push_back(hit.value);
      rows << QStringLiteral("0x%1  = %2")
                  .arg(hit.address, 16, 16, QLatin1Char('0'))
                  .arg(formatHitValue(hit.value, widthIdxCopy));
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows, hits, vals]() {
          finishOnUi(ok, err, rows, hits, vals, /*updateHits=*/true);
        },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::startPointerScan(quint32 pid, quint64 target, quint32 maxOffset,
                                        bool pointer64, int depth, quint32 maxOffsetOuter) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  if (target == 0) {
    emit scanFailed(QStringLiteral("无效目标地址"));
    return;
  }
  if (depth < 1) depth = 1;
  if (depth > 4) depth = 4;

  busy_.store(true);
  lastScanKind_ = QStringLiteral("pointer");
  emit log(QStringLiteral("ScanWorker：指针扫 depth=%1 pid=%2 target=0x%3 maxOff=0x%4 outer=0x%5")
               .arg(depth)
               .arg(pid)
               .arg(target, 0, 16)
               .arg(maxOffset, 0, 16)
               .arg(maxOffsetOuter, 0, 16));
  emit scanStarted();

  std::thread([this, pid, target, maxOffset, pointer64, depth, maxOffsetOuter]() {
    novus_scan::PointerScanner scanner;
    novus_scan::PointerScanRequest req;
    req.pid = pid;
    req.target = target;
    req.maxOffset = maxOffset;
    req.maxOffsetOuter = maxOffsetOuter;
    req.maxOffsetOuter2 = maxOffsetOuter;
    req.maxOffsetOuter3 = maxOffsetOuter;
    req.depth = depth;
    req.pointer64 = pointer64;
    const auto result = scanner.scan(req);

    QStringList rows;
    QVector<quint64> hits;
    QVector<quint64> vals;
    rows.reserve(static_cast<int>(result.hits.size()));
    for (const auto& h : result.hits) {
      if (h.depth >= 4) {
        hits.push_back(h.outer3Address);
        vals.push_back(h.outer3PointsTo);
        rows << QStringLiteral(
                    "p4@0x%1 →+0x%2→ p3@0x%3 →+0x%4→ p2@0x%5 →+0x%6→ p1@0x%7 →+0x%8→ 0x%9")
                    .arg(h.outer3Address, 0, 16)
                    .arg(h.outer3Offset, 0, 16)
                    .arg(h.outer2Address, 0, 16)
                    .arg(h.outer2Offset, 0, 16)
                    .arg(h.outerAddress, 0, 16)
                    .arg(h.outerOffset, 0, 16)
                    .arg(h.pointerAddress, 0, 16)
                    .arg(h.offset, 0, 16)
                    .arg(h.pointsTo, 0, 16);
      } else if (h.depth >= 3) {
        hits.push_back(h.outer2Address);
        vals.push_back(h.outer2PointsTo);
        rows << QStringLiteral("p3@0x%1 →+0x%2→ p2@0x%3 →+0x%4→ p1@0x%5 →+0x%6→ 0x%7")
                    .arg(h.outer2Address, 0, 16)
                    .arg(h.outer2Offset, 0, 16)
                    .arg(h.outerAddress, 0, 16)
                    .arg(h.outerOffset, 0, 16)
                    .arg(h.pointerAddress, 0, 16)
                    .arg(h.offset, 0, 16)
                    .arg(h.pointsTo, 0, 16);
      } else if (h.depth >= 2) {
        hits.push_back(h.outerAddress);
        vals.push_back(h.outerPointsTo);
        rows << QStringLiteral("p2@0x%1 →+0x%2→ p1@0x%3 →+0x%4→ 0x%5")
                    .arg(h.outerAddress, 0, 16)
                    .arg(h.outerOffset, 0, 16)
                    .arg(h.pointerAddress, 0, 16)
                    .arg(h.offset, 0, 16)
                    .arg(h.pointsTo, 0, 16);
      } else {
        hits.push_back(h.pointerAddress);
        vals.push_back(h.pointsTo);
        rows << QStringLiteral("ptr@0x%1 → 0x%2  off=+0x%3")
                    .arg(h.pointerAddress, 0, 16)
                    .arg(h.pointsTo, 0, 16)
                    .arg(h.offset, 0, 16);
      }
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows, hits, vals]() {
          finishOnUi(ok, err, rows, hits, vals, /*updateHits=*/true);
        },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::startAobScan(quint32 pid, const QString& pattern, const QString& module) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  const QString pat = pattern.trimmed();
  if (pat.isEmpty()) {
    emit scanFailed(QStringLiteral("AOB 模式为空（例：48 8B ?? C3）"));
    return;
  }

  busy_.store(true);
  lastWidthIndex_ = 0;
  const QString mod = module.trimmed();
  lastScanKind_ = QStringLiteral("aob");
  lastAobModule_ = mod;
  emit log(QStringLiteral("ScanWorker：AOB 扫 pid=%1 pattern=%2 module=%3")
               .arg(pid)
               .arg(pat)
               .arg(mod.isEmpty() ? QStringLiteral("(全进程)") : mod));
  emit scanStarted();

  const std::string patStd = pat.toStdString();
  const std::string modStd = mod.toStdString();
  std::thread([this, pid, patStd, modStd]() {
    novus_scan::AobScanner scanner;
    novus_scan::AobScanRequest req;
    req.pid = pid;
    req.pattern = patStd;
    req.moduleName = modStd;
    const auto result = scanner.scan(req);

    QStringList rows;
    QVector<quint64> hits;
    QVector<quint64> vals;
    rows.reserve(static_cast<int>(result.hits.size()));
    for (const auto& h : result.hits) {
      hits.push_back(h.address);
      vals.push_back(h.value);
      rows << QStringLiteral("0x%1  = 0x%2  [AOB]")
                  .arg(h.address, 0, 16)
                  .arg(h.value, 0, 16);
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows, hits, vals]() {
          finishOnUi(ok, err, rows, hits, vals, /*updateHits=*/true);
        },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::startStringScan(quint32 pid, const QString& text, bool utf16,
                                       bool caseInsensitive, bool regex) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  const QString t = text;
  if (t.isEmpty()) {
    emit scanFailed(QStringLiteral("字符串为空"));
    return;
  }
  busy_.store(true);
  lastWidthIndex_ = 0;
  lastScanKind_ = QStringLiteral("string");
  emit log(QStringLiteral("ScanWorker：字符串扫 pid=%1 enc=%2 mode=%3 text=%4")
               .arg(pid)
               .arg(utf16 ? QStringLiteral("UTF-16LE") : QStringLiteral("ASCII"))
               .arg(regex ? (caseInsensitive ? QStringLiteral("regex/i") : QStringLiteral("regex"))
                          : (caseInsensitive ? QStringLiteral("insensitive") : QStringLiteral("exact")))
               .arg(t));
  emit scanStarted();

  const std::string textStd = t.toUtf8().toStdString();
  std::thread([this, pid, textStd, utf16, caseInsensitive, regex]() {
    novus_scan::StringScanner scanner;
    novus_scan::StringScanRequest req;
    req.pid = pid;
    req.text = textStd;
    req.encoding =
        utf16 ? novus_scan::StringEncoding::Utf16Le : novus_scan::StringEncoding::Ascii;
    req.caseInsensitive = caseInsensitive;
    req.regex = regex;
    req.wildcard = !regex && (textStd.find('*') != std::string::npos ||
                              textStd.find('?') != std::string::npos);
    const auto result = scanner.scan(req);

    QStringList rows;
    QVector<quint64> hits;
    QVector<quint64> vals;
    rows.reserve(static_cast<int>(result.hits.size()) + (result.truncated ? 1 : 0));
    if (result.truncated) {
      rows << QStringLiteral("（已截断 · D73 字符串子集）");
    }
    for (const auto& h : result.hits) {
      hits.push_back(h.address);
      vals.push_back(h.value);
      rows << QStringLiteral("0x%1  = 0x%2  [STR]")
                  .arg(h.address, 0, 16)
                  .arg(h.value, 0, 16);
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows, hits, vals]() {
          finishOnUi(ok, err, rows, hits, vals, /*updateHits=*/true);
        },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::runThinAa(quint32 pid, const QString& script) {
  if (busy_.load()) {
    emit scanFailed(QStringLiteral("已有扫描在进行"));
    return;
  }
  if (pid == 0) {
    emit scanFailed(QStringLiteral("无效 pid（请先附加进程）"));
    return;
  }
  if (script.trimmed().isEmpty()) {
    emit scanFailed(QStringLiteral("AA 脚本为空"));
    return;
  }

  busy_.store(true);
  lastScanKind_ = QStringLiteral("aa");
  emit log(QStringLiteral("ScanWorker：薄 AA 执行 pid=%1").arg(pid));
  emit scanStarted();

  const std::string scriptStd = script.toUtf8().toStdString();
  std::thread([this, pid, scriptStd]() {
    novus_scan::ThinAaRunner runner;
    novus_scan::ThinAaRequest req;
    req.pid = pid;
    req.script = scriptStd;
    const auto result = runner.run(req);

    QStringList rows;
    if (result.ok) {
      const QString logText = QString::fromStdString(result.log);
      for (const QString& line : logText.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        rows << line;
      }
      for (const auto& a : result.allocs) {
        rows << QStringLiteral("[AA] alloc %1 @ 0x%2 size=%3")
                    .arg(QString::fromStdString(a.name))
                    .arg(a.address, 0, 16)
                    .arg(a.size);
      }
    }
    const QString err = QString::fromStdString(result.error);
    const bool ok = result.ok;
    QMetaObject::invokeMethod(
        this,
        [this, ok, err, rows]() {
          finishOnUi(ok, err, rows, {}, {}, /*updateHits=*/false);
        },
        Qt::QueuedConnection);
  }).detach();
}

void ScanWorkerClient::cancel() {
  if (!busy_.load()) return;
  if (scanner_) scanner_->requestCancel();
  emit log(QStringLiteral("ScanWorker：请求取消（novus_scan）"));
}
