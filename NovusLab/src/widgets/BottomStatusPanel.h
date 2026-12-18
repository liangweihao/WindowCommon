#pragma once

#include <QStringList>
#include <QWidget>

class QCheckBox;
class QCheckBox;
class QPlainTextEdit;
class QLabel;
class QPushButton;
class QLineEdit;

class BottomStatusPanel : public QWidget {
  Q_OBJECT
public:
  explicit BottomStatusPanel(QWidget* parent = nullptr);

  /** D95 ★A：底栏日志纯文本（导出用；含过滤后可见行）。 */
  QString logPlainText() const;

public slots:
  void appendLog(const QString& line);
  void setProblem(const QString& text);
  void setTaskStatus(const QString& text);
  /** D99 ★A：清空源缓冲并刷新显示。 */
  void clearLog();

signals:
  void exportLogRequested();
  /** D134 ★B：复制底栏可见日志。 */
  void copyLogRequested();
  /** G-LOG-GO：光标所在日志行，交给主窗跟最后一处地址。 */
  void followLogLineRequested(const QString& line);

private:
  void applyLogFilter();

  QPlainTextEdit* log_ = nullptr;
  QLabel* problem_ = nullptr;
  QLabel* task_ = nullptr;
  QPushButton* exportBtn_ = nullptr;
  QPushButton* copyLogBtn_ = nullptr;
  QPushButton* clearBtn_ = nullptr;
  QPushButton* followLogBtn_ = nullptr;
  QLineEdit* filterEdit_ = nullptr;
  QCheckBox* onlyConclusionBox_ = nullptr;  // R-461
  QCheckBox* onlyWarnErrorBox_ = nullptr;   // R-771：仅错误/警告（可与仅结论叠 AND）
  QLabel* logMatchLabel_ = nullptr;         // R-463
  QStringList allLogLines_;  // D99：过滤源
};
