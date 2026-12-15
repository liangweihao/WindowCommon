#pragma once

#include <QObject>
#include <QStringList>
#include <QVector>

#include <atomic>
#include <cstdint>
#include <memory>

namespace novus_scan {
class ExactDwordScanner;
enum class ScanWidth : std::uint8_t;
enum class NextMode : std::uint8_t;
}

/** D49/D51/D65/D75：工人线程调 novus_scan；持 lastHits_+lastValues_。 */
class ScanWorkerClient : public QObject {
  Q_OBJECT
public:
  explicit ScanWorkerClient(QObject* parent = nullptr);
  ~ScanWorkerClient() override;

  bool isBusy() const { return busy_.load(); }
  bool hasHits() const { return !lastHits_.isEmpty(); }
  int hitCount() const { return lastHits_.size(); }

public slots:
  /**
   * 首扫：width 0=byte 1=word 2=dword 3=qword 4=float 5=double(D78)。
   * firstMode 0=精确 1=未知 2=区间 3=大于 4=小于。
   */
  void startExactScan(quint32 pid, const QString& valueText, int widthIndex, int firstMode = 0,
                      bool floatRounded = false, int floatDigits = 0);
  /**
   * 再次：nextMode 0=精确 1=变动 2=未变 3=增加 4=减少 5=区间 6=大于 7=小于 8/9=增减量。
   * 精确/区间/大于/小于/增减量须填 value；其余可忽略 value。
   * floatRounded：D80 Float/Double 相对容差；floatDigits：D91 位数窗。
   */
  void startNextScan(quint32 pid, const QString& valueText, int widthIndex, int nextMode,
                     bool floatRounded = false, int floatDigits = 0);
  /** D66/D71：指针扫 depth=1|2。 */
  void startPointerScan(quint32 pid, quint64 target, quint32 maxOffset, bool pointer64,
                        int depth = 1, quint32 maxOffsetOuter = 0x1000);
  /** D69 ★B：薄 AOB（`48 8B ?? C3`）。 */
  /** D89：module 非空则只扫该模块（空=全进程）。 */
  void startAobScan(quint32 pid, const QString& pattern, const QString& module = QString());
  /** D73/D76/D83/D84：字符串扫；utf16；caseInsensitive；regex。 */
  void startStringScan(quint32 pid, const QString& text, bool utf16, bool caseInsensitive = false,
                       bool regex = false);
  /** D84 ★A：薄 AA（alloc/label/org/db…）；不改 hits。 */
  void runThinAa(quint32 pid, const QString& script);
  /** 上次精确扫宽度索引（入表用）；AOB 后仍保留上次，默认 dword。 */
  int lastWidthIndex() const { return lastWidthIndex_; }
  /** R-591：上次扫种类 exact|next|pointer|aob|string|aa|clear。 */
  QString lastScanKind() const { return lastScanKind_; }
  /** R-591：上次 AOB 限模块（空=全进程）。 */
  QString lastAobModule() const { return lastAobModule_; }
  void clearHits();
  void cancel();

signals:
  void scanStarted();
  void scanFinished(const QStringList& rows);
  void scanFailed(const QString& reason);
  void log(const QString& line);
  void hitsChanged(bool hasHits);

private:
  bool parseValue(const QString& text, int widthIndex, quint64* out, QString* error) const;
  /** D75：解析 `lo..hi` / `lo-hi`；成功写 lo/hi。 */
  bool parseBetween(const QString& text, int widthIndex, quint64* lo, quint64* hi,
                    QString* error) const;
  QString formatHitValue(quint64 rawBits, int widthIndex) const;
  novus_scan::ScanWidth widthFromIndex(int widthIndex) const;
  void finishOnUi(bool ok, const QString& error, const QStringList& rows,
                  const QVector<quint64>& newHits, const QVector<quint64>& newValues,
                  bool updateHits);

  std::atomic<bool> busy_{false};
  std::shared_ptr<novus_scan::ExactDwordScanner> scanner_;
  QVector<quint64> lastHits_;
  QVector<quint64> lastValues_;
  int lastWidthIndex_ = 2;  // dword
  QString lastScanKind_;
  QString lastAobModule_;
};
