#pragma once

#include <QWidget>

class QTabWidget;
class QListWidget;

/**
 * 设置内容页：只做内容，不自己当主窗。
 * 打开路径：顶栏「设置 → 打开设置…」→ `MainWindow::openSettingsDialog`
 * → `makeIndependentDialog` + **show()**（独立浮动窗）。
 * 禁止：模式 Tab、塞进 stacked、`exec()` 模态。
 */
class SettingsModePage : public QWidget {
  Q_OBJECT
 public:
  explicit SettingsModePage(QWidget* parent = nullptr);

  QListWidget* stubsList() const { return stubsList_; }

 signals:
  void openDebugTipsRequested();
  void openCapabilityLedgerRequested();
  void toggleBottomLogRequested(bool on);
  void noticeRequested(const QString& problem, const QString& conclusion);

 private:
  QTabWidget* tabs_ = nullptr;
  QListWidget* stubsList_ = nullptr;
};
