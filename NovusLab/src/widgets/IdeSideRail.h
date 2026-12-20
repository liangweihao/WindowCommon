#pragma once

#include <QHash>
#include <QString>
#include <QVector>
#include <QWidget>

class QAction;
class QFrame;
class QStackedWidget;
class QToolButton;
class QVBoxLayout;
class QResizeEvent;

/**
 * JetBrains / AS 式侧栏：外侧竖条按钮 + 可展开内容区。
 * 同侧互斥展开；再点当前钮收起；可在工具间切换。
 * 展开后外宽由父级 QSplitter 拖拽；内容区随栏拉伸（G-UX-SPLIT-DISASM）。
 */
class IdeSideRail : public QWidget {
  Q_OBJECT
 public:
  enum class Edge { Left, Right };

  static constexpr int kStripWidth = 28;
  static constexpr int kPanelMinWidth = 160;
  static constexpr int kPanelMaxWidth = 900;

  explicit IdeSideRail(Edge edge, QWidget* parent = nullptr);

  /** 注册工具；content 会挂进内容区。返回内部序号。 */
  int addTool(const QString& id, const QString& title, QWidget* content,
              const QString& tip = QString());

  QString expandedId() const { return expandedId_; }
  void setExpandedId(const QString& id);
  bool isToolExpanded(const QString& id) const;
  void setToolWanted(const QString& id, bool wanted);
  bool toolWanted(const QString& id) const;

  /** 整条侧栏显隐（离开调试模式时收）。 */
  void setRailActive(bool on);
  bool isRailActive() const { return railActive_; }

  QAction* toggleAction(const QString& id) const;
  QStringList toolIds() const;

  void setPanelWidth(int w);
  int panelWidth() const;
  /** 收起=竖条宽；展开=竖条+面板记忆宽（供 Splitter 初值）。 */
  int preferredOuterWidth() const;

  QSize sizeHint() const override;
  QSize minimumSizeHint() const override;

 signals:
  void expandedChanged(const QString& id);

 protected:
  void resizeEvent(QResizeEvent* event) override;

 private:
  struct Tool {
    QString id;
    QString title;
    QWidget* content = nullptr;
    QToolButton* button = nullptr;
    QAction* action = nullptr;
    bool wanted = true;
  };

  void rebuildStrip();
  void applyExpandedUi();
  int indexOfId(const QString& id) const;
  void onStripClicked(int index);

  Edge edge_ = Edge::Left;
  bool railActive_ = true;
  bool syncingWidth_ = false;
  QString expandedId_;
  int panelWidth_ = 300;

  QWidget* strip_ = nullptr;
  QVBoxLayout* stripLay_ = nullptr;
  QFrame* panel_ = nullptr;
  QStackedWidget* stack_ = nullptr;
  QVector<Tool> tools_;
  QHash<QString, int> idIndex_;
};
