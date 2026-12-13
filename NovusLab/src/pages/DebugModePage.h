#pragma once

#include <QWidget>

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

/** 模式 A：调试子集；D54 Soft；D58/59/63 HW；D60/62 Mem。 */
class DebugModePage : public QWidget {
  Q_OBJECT
public:
  explicit DebugModePage(QWidget* parent = nullptr);

  void setAttached(bool attached);
  void showDisconnectedReadonly(bool on);
  void setEnterDebugEnabled(bool on);
  void setStoppedSnapshot(const QStringList& disasmLines, const QString& regsText);
  void setBreakpointRows(const QStringList& rows);
  void setBreakpointUiEnabled(bool on);
  /** D67 ★A/★B：闸停刷新模块/线程。 */
  void setModuleRows(const QStringList& rows);
  void setThreadRows(const QStringList& rows);

signals:
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void enterDebugRequested();
  /** 反汇行解析出的绝对地址（D54 SoftBP）。 */
  void breakpointAddressRequested(quint64 addr);
  /** D58 ★A：反汇当前行 → 执行型 HW。 */
  void hardwareBreakpointAddressRequested(quint64 addr);
  /** D59/D63：地址 + size(1/2/4/8) → 写 HW。 */
  void hardwareWriteBreakpointAddressRequested(quint64 addr, quint32 sizeBytes);
  /**
   * D60/D62：基址+长度+类型 → 内存断。
   * @param kind 0=Write 1=Read 2=Execute
   */
  void memoryBreakpointRequested(quint64 base, quint64 sizeBytes, int kind);
  void deleteBreakpointRequested(quint64 addr);
  /** D57/D64：对选中断点设 breakCondition（Soft/HW/Mem；空=清条件）。 */
  void breakpointConditionRequested(quint64 addr, const QString& expression);
  /** D64 ★C：条件语法帮助。 */
  void conditionHelpRequested();
  /** D64 ★F：Graph / Source。 */
  void graphRequested();
  void sourceRequested();
  /** D66 ★C：薄 Trace。 */
  void traceRequested();
  /** D67 ★C：调用栈薄列表。 */
  void callStackRequested();
  /** D68 ★A/★B：Memory map / Dump。 */
  void memoryMapRequested();
  void memoryDumpRequested();
  /** D72 ★A：双击线程 TID。 */
  void threadSelected(quint32 tid);
  /** D72 ★B：栈数据窗。 */
  void stackDumpRequested();
  /** D74 ★A：挂起/恢复选中线程。 */
  void threadSuspendRequested(quint32 tid);
  void threadResumeRequested(quint32 tid);

protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  static bool parseHexAddr(const QString& token, quint64* out);
  bool parseAddrFromDisasmLine(const QString& line, quint64* out) const;
  bool parseAddrFromBpRow(const QString& row, quint64* out) const;
  /** 反汇光标行地址；失败返回 false。 */
  bool currentDisasmAddr(quint64* out) const;

  QWidget* banner_ = nullptr;
  QPushButton* enterDebugBtn_ = nullptr;
  QPushButton* deleteBpBtn_ = nullptr;
  QPushButton* condBpBtn_ = nullptr;
  QPushButton* hwBpBtn_ = nullptr;
  QPushButton* hwWriteBpBtn_ = nullptr;
  QPushButton* memBpBtn_ = nullptr;
  QListWidget* modules_ = nullptr;
  QListWidget* threads_ = nullptr;
  QListWidget* breakpoints_ = nullptr;
  QPlainTextEdit* disasm_ = nullptr;
  QPlainTextEdit* regs_ = nullptr;
  QLabel* status_ = nullptr;
  bool bpUiEnabled_ = false;
};
