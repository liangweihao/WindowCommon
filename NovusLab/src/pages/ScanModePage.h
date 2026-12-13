#pragma once

#include <QWidget>

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QLineEdit;

/** 模式 B：扫描 + 地址表（D49/D52/D65）。 */
class ScanModePage : public QWidget {
  Q_OBJECT
public:
  explicit ScanModePage(QWidget* parent = nullptr);

  void setAttached(bool attached);

signals:
  void attachRequested();
  /** widthIndex: 0..4；firstMode: 0=精确 1=未知 2=区间 3=大于 4=小于 */
  void startScanRequested(const QString& valueText, int widthIndex, int firstMode);
  /** nextMode: 0=精确 1=变动 2=未变 3=增加 4=减少 5=区间 6=大于 7=小于 */
  void nextScanRequested(const QString& valueText, int widthIndex, int nextMode);
  void cancelScanRequested();
  /** D66 ★D：一层指针扫。 */
  void pointerScanRequested();
  /** D69 ★B：薄 AOB。 */
  void aobScanRequested();
  /** D73 ★A：字符串扫。 */
  void stringScanRequested();
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  /** D69 ★A：带宽度入表（widthIndex 0..3 → 1/2/4/8）。 */
  void addResultToTableRequested(quint64 address, quint64 value, int widthIndex);
  void tableSetValueRequested(int index, quint64 value);
  void tableFreezeRequested(int index, bool frozen);
  void tableRemoveRequested(int index);
  /** D71 ★A：表存盘/加载。 */
  void tableSaveRequested();
  void tableLoadRequested();
  /** D73 ★B：设分组。 */
  void tableGroupRequested(int index, const QString& group);

public slots:
  void setScanRunning(bool running);
  void setNextScanEnabled(bool enabled);
  void setResultsStub(const QStringList& rows);
  void setAddressTableRows(const QStringList& displayRows);

private:
  bool parseResultLine(const QString& line, quint64* address, quint64* value) const;
  void refreshNextScanButton();

  QWidget* banner_ = nullptr;
  QPushButton* bannerAttach_ = nullptr;
  QComboBox* widthBox_ = nullptr;
  QComboBox* firstModeBox_ = nullptr;
  QComboBox* nextModeBox_ = nullptr;
  QLineEdit* valueEdit_ = nullptr;
  QPushButton* scanBtn_ = nullptr;
  QPushButton* nextScanBtn_ = nullptr;
  QListWidget* results_ = nullptr;
  bool nextScanAllowed_ = false;
  QListWidget* addressTable_ = nullptr;
  QLineEdit* tableValueEdit_ = nullptr;
  QPushButton* tableWriteBtn_ = nullptr;
  QPushButton* tableFreezeBtn_ = nullptr;
  QPushButton* tableRemoveBtn_ = nullptr;
  QLabel* status_ = nullptr;
  bool scanRunning_ = false;
};
