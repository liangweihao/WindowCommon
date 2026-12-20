#pragma once

#include <QWidget>
#include <QVector>

class QAction;
class QCheckBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QTreeWidget;
class QTreeWidgetItem;
class PeLayoutStrip;
struct WC_PeInfo;

/** 模式 W：PE / Path / API（WC）。 */
class InspectModePage : public QWidget {
  Q_OBJECT
public:
  explicit InspectModePage(QWidget* parent = nullptr);

  /** 解析 path 并刷新 PE 概览；失败写 errOut（可空）并更新页内状态。 */
  bool loadPeFile(const QString& path, QString* errOut = nullptr, int* sectionCount = nullptr,
                  int* exportCount = nullptr, int* importCount = nullptr);
  /** 最近一次成功打开的 PE。没有打开过返回 false。 */
  bool loadedPeEntry(QString* pathOut, quint32* entryRvaOut) const;

  /** 兼容：把原文塞进树「原文」节点（调试/旧调用）。 */
  void setPeText(const QString& text);

  /** I2.3：随 InspectHostBridge::hostReady 刷新横幅与 Path/API 钮。 */
  void setHostReady(bool ready);
  bool apiHitStopEnabled() const;

  /** FB-Chrome：命令进顶栏「检视」；页内按钮墙隐藏。 */
  void populateTopMenus(QMenu* inspectMenu);

signals:
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  void loadPeRequested();
  void followPeEntryRequested();
  /** hostReady 时点 Path：壳侧试走 wc_path（预期 I4 诚实失败）。 */
  void pathHostActionRequested();
  /** hostReady 时点 API：壳侧试走或提示 I3。 */
  void apiHostActionRequested();
  /** D65 ★B：勾选变化 → 是否命中闸停。 */
  void apiHitStopChanged(bool stopOnHit);

private:
  void refreshHostChrome();
  void hidePageCommandChrome();
  void setupObjectContextMenus();
  void syncInspectMenuActions();
  void showPeBody();
  void clearPeUi();
  void fillBasicInfo(const struct WC_PeInfo& info, const QString& path);
  void fillBasicInfoError(const QString& path, const QString& msg);
  void rebuildTreeFromBuffers(const QString& sectionsText, int sectionN,
                              const QString& exportsText, int exportN,
                              const QString& importsText, int importN);
  void fillPeLayoutMap(const struct WC_PeInfo& info, const QString& sectionsText);
  void clearPeLayoutMap();
  void applySearchFilter();
  QString dumpPlainText() const;
  static void setItemMatchVisible(QTreeWidgetItem* item, const QString& needle, bool* anyShown);

  QWidget* peBody_ = nullptr;
  QLabel* pathLabel_ = nullptr;
  QLineEdit* searchEdit_ = nullptr;
  QLabel* filterHint_ = nullptr;
  QWidget* infoHost_ = nullptr;
  QFormLayout* infoForm_ = nullptr;
  PeLayoutStrip* peMapStrip_ = nullptr;
  QLabel* peMapTitle_ = nullptr;
  QLabel* peMapLegend_ = nullptr;
  QLabel* peMapDetail_ = nullptr;
  QTreeWidget* peTree_ = nullptr;
  QTreeWidgetItem* secRoot_ = nullptr;
  QTreeWidgetItem* expRoot_ = nullptr;
  QTreeWidgetItem* impRoot_ = nullptr;

  QWidget* emptyHost_ = nullptr;
  QLabel* status_ = nullptr;
  QLabel* hostBanner_ = nullptr;
  QWidget* hiddenChromeHost_ = nullptr;
  QPushButton* loadPeBtn_ = nullptr;
  QPushButton* followEntryBtn_ = nullptr;
  QString loadedPePath_;
  quint32 loadedEntryRva_ = 0;
  bool loadedPeOk_ = false;
  QPushButton* pathBtn_ = nullptr;
  QPushButton* apiBtn_ = nullptr;
  QCheckBox* apiHitStopChk_ = nullptr;
  QAction* apiHitStopAct_ = nullptr;
  QMenu* inspectMenu_ = nullptr;
  bool hostReady_ = false;
  QVector<QLabel*> infoValueLabels_;
};
