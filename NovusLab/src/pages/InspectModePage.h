#pragma once

#include <QWidget>

class QCheckBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

/** 模式 W：PE / Path / API（WC）。 */
class InspectModePage : public QWidget {
  Q_OBJECT
public:
  explicit InspectModePage(QWidget* parent = nullptr);

  /** 解析 path 并刷新 PE 概览；失败写 errOut（可空）并更新页内状态。 */
  bool loadPeFile(const QString& path, QString* errOut = nullptr);

  void setPeText(const QString& text);

  /** I2.3：随 InspectHostBridge::hostReady 刷新横幅与 Path/API 钮。 */
  void setHostReady(bool ready);
  bool apiHitStopEnabled() const;

signals:
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void loadPeRequested();
  /** hostReady 时点 Path：壳侧试走 wc_path（预期 I4 诚实失败）。 */
  void pathHostActionRequested();
  /** hostReady 时点 API：壳侧试走或提示 I3。 */
  void apiHostActionRequested();
  /** D65 ★B：勾选变化 → 是否命中闸停。 */
  void apiHitStopChanged(bool stopOnHit);

private:
  void refreshHostChrome();

  QPlainTextEdit* peView_ = nullptr;
  QLabel* status_ = nullptr;
  QLabel* hostBanner_ = nullptr;
  QPushButton* pathBtn_ = nullptr;
  QPushButton* apiBtn_ = nullptr;
  QCheckBox* apiHitStopChk_ = nullptr;
  bool hostReady_ = false;
};
