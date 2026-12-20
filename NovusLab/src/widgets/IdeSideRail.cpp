#include "widgets/IdeSideRail.h"

#include "theme/CoderNightTheme.h"

#include <QAction>
#include <QFrame>
#include <QHBoxLayout>
#include <QResizeEvent>
#include <QSettings>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

namespace {
constexpr int kStripW = IdeSideRail::kStripWidth;
constexpr int kPanelMin = IdeSideRail::kPanelMinWidth;
constexpr int kPanelMax = IdeSideRail::kPanelMaxWidth;
}  // namespace

IdeSideRail::IdeSideRail(Edge edge, QWidget* parent)
    : QWidget(parent), edge_(edge) {
  auto* root = new QHBoxLayout(this);
  root->setContentsMargins(0, 0, 0, 0);
  root->setSpacing(0);

  strip_ = new QWidget(this);
  strip_->setObjectName(QStringLiteral("ideSideStrip"));
  strip_->setFixedWidth(kStripW);
  stripLay_ = new QVBoxLayout(strip_);
  stripLay_->setContentsMargins(0, 0, 0, 0);
  stripLay_->setSpacing(0);
  stripLay_->addStretch(1);

  panel_ = new QFrame(this);
  panel_->setObjectName(QStringLiteral("ideSidePanel"));
  panel_->setFrameShape(QFrame::NoFrame);
  auto* panelLay = new QVBoxLayout(panel_);
  panelLay->setContentsMargins(0, 0, 0, 0);
  panelLay->setSpacing(0);
  stack_ = new QStackedWidget(panel_);
  panelLay->addWidget(stack_, 1);
  panel_->setMinimumWidth(kPanelMin);
  panel_->setMaximumWidth(16777215);
  panel_->hide();

  strip_->setStyleSheet(
      QStringLiteral(
          "QWidget#ideSideStrip { background: %1; border: none; }"
          "QToolButton { color: %2; background: transparent; border: none; "
          "padding: 1px 0px; margin: 0; font-size: 12px; font-weight: 600; }"
          "QToolButton:hover { background: %3; color: %4; }"
          "QToolButton:checked { background: %5; color: %4; }")
          .arg(CoderNight::panelBg().name(), CoderNight::fgDim().name(),
               CoderNight::rowBg().name(), CoderNight::fg().name(),
               CoderNight::selectionBg().name()));
  const QString borderSide =
      edge_ == Edge::Left ? QStringLiteral("border-right") : QStringLiteral("border-left");
  panel_->setStyleSheet(
      QStringLiteral("QFrame#ideSidePanel { background: %1; border: none; %2: 1px solid %3; }")
          .arg(CoderNight::editorBg().name(), borderSide, CoderNight::border().name()));

  if (edge_ == Edge::Left) {
    root->addWidget(strip_);
    root->addWidget(panel_, 1);
  } else {
    root->addWidget(panel_, 1);
    root->addWidget(strip_);
  }

  {
    QSettings st;
    const QString key = edge_ == Edge::Left ? QStringLiteral("ideSideRail/leftWidth")
                                            : QStringLiteral("ideSideRail/rightWidth");
    panelWidth_ = qBound(kPanelMin, st.value(key, 300).toInt(), kPanelMax);
  }
  setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  applyExpandedUi();
}

int IdeSideRail::addTool(const QString& id, const QString& title, QWidget* content,
                         const QString& tip) {
  if (id.isEmpty() || !content || !stack_) return -1;
  if (idIndex_.contains(id)) return idIndex_.value(id);

  Tool t;
  t.id = id;
  t.title = title;
  t.content = content;
  content->setParent(stack_);
  content->show();
  stack_->addWidget(content);

  auto* btn = new QToolButton(strip_);
  btn->setCheckable(true);
  btn->setAutoRaise(true);
  btn->setToolButtonStyle(Qt::ToolButtonTextOnly);
  QString vertical;
  for (const QChar& ch : title) {
    if (!vertical.isEmpty()) vertical += QLatin1Char('\n');
    vertical += ch;
  }
  btn->setText(vertical);
  btn->setToolTip(tip.isEmpty() ? title : tip);
  btn->setFixedWidth(kStripW);
  btn->setMinimumHeight(0);
  const int idx = tools_.size();
  connect(btn, &QToolButton::clicked, this, [this, idx](bool) { onStripClicked(idx); });
  t.button = btn;

  auto* act = new QAction(title, this);
  act->setCheckable(true);
  act->setToolTip(tip.isEmpty() ? QStringLiteral("展开/收起「%1」").arg(title) : tip);
  connect(act, &QAction::toggled, this, [this, id](bool on) {
    if (on)
      setExpandedId(id);
    else if (expandedId_ == id)
      setExpandedId(QString());
  });
  t.action = act;

  {
    QSettings st;
    const QString wkey = QStringLiteral("ideSideRail/wanted/%1").arg(id);
    t.wanted = st.value(wkey, true).toBool();
  }

  tools_.push_back(t);
  idIndex_.insert(id, idx);
  rebuildStrip();
  return idx;
}

void IdeSideRail::rebuildStrip() {
  if (!stripLay_) return;
  while (stripLay_->count() > 0) {
    QLayoutItem* it = stripLay_->takeAt(0);
    delete it;
  }
  for (const Tool& t : tools_) {
    if (t.button) stripLay_->addWidget(t.button, 0, Qt::AlignHCenter);
  }
  stripLay_->addStretch(1);
}

void IdeSideRail::onStripClicked(int index) {
  if (index < 0 || index >= tools_.size()) return;
  const QString& id = tools_.at(index).id;
  if (expandedId_ == id)
    setExpandedId(QString());
  else
    setExpandedId(id);
}

void IdeSideRail::setExpandedId(const QString& id) {
  if (!id.isEmpty() && !idIndex_.contains(id)) return;
  if (expandedId_ == id) {
    applyExpandedUi();
    return;
  }
  expandedId_ = id;
  if (!id.isEmpty()) {
    Tool& t = tools_[idIndex_.value(id)];
    t.wanted = true;
    QSettings().setValue(QStringLiteral("ideSideRail/wanted/%1").arg(id), true);
  }
  {
    QSettings st;
    const QString key = edge_ == Edge::Left ? QStringLiteral("ideSideRail/leftExpanded")
                                            : QStringLiteral("ideSideRail/rightExpanded");
    st.setValue(key, expandedId_);
  }
  applyExpandedUi();
  emit expandedChanged(expandedId_);
}

bool IdeSideRail::isToolExpanded(const QString& id) const {
  return !id.isEmpty() && expandedId_ == id && panel_ && panel_->isVisible();
}

void IdeSideRail::setToolWanted(const QString& id, bool wanted) {
  const int i = indexOfId(id);
  if (i < 0) return;
  tools_[i].wanted = wanted;
  QSettings().setValue(QStringLiteral("ideSideRail/wanted/%1").arg(id), wanted);
  if (!wanted && expandedId_ == id) setExpandedId(QString());
  if (tools_[i].action && tools_[i].action->isChecked() != (wanted && expandedId_ == id)) {
    const bool block = tools_[i].action->blockSignals(true);
    tools_[i].action->setChecked(wanted && expandedId_ == id);
    tools_[i].action->blockSignals(block);
  }
}

bool IdeSideRail::toolWanted(const QString& id) const {
  const int i = indexOfId(id);
  return i >= 0 ? tools_.at(i).wanted : false;
}

void IdeSideRail::setRailActive(bool on) {
  railActive_ = on;
  setVisible(on);
  if (!on) {
    if (panel_) panel_->hide();
    for (Tool& t : tools_) {
      if (t.button) t.button->setChecked(false);
      if (t.action) {
        const bool b = t.action->blockSignals(true);
        t.action->setChecked(false);
        t.action->blockSignals(b);
      }
    }
  } else {
    applyExpandedUi();
  }
}

QAction* IdeSideRail::toggleAction(const QString& id) const {
  const int i = indexOfId(id);
  return i >= 0 ? tools_.at(i).action : nullptr;
}

QStringList IdeSideRail::toolIds() const {
  QStringList out;
  for (const Tool& t : tools_) out << t.id;
  return out;
}

void IdeSideRail::setPanelWidth(int w) {
  panelWidth_ = qBound(kPanelMin, w, kPanelMax);
  QSettings st;
  const QString key = edge_ == Edge::Left ? QStringLiteral("ideSideRail/leftWidth")
                                          : QStringLiteral("ideSideRail/rightWidth");
  st.setValue(key, panelWidth_);
  updateGeometry();
}

int IdeSideRail::panelWidth() const { return panelWidth_; }

int IdeSideRail::preferredOuterWidth() const {
  return expandedId_.isEmpty() ? kStripW : (kStripW + panelWidth_);
}

QSize IdeSideRail::sizeHint() const {
  return QSize(preferredOuterWidth(), 240);
}

QSize IdeSideRail::minimumSizeHint() const {
  return QSize(expandedId_.isEmpty() ? kStripW : (kStripW + kPanelMin), 120);
}

void IdeSideRail::resizeEvent(QResizeEvent* event) {
  QWidget::resizeEvent(event);
  if (!panel_ || !panel_->isVisible() || syncingWidth_) return;
  const int pw = width() - kStripW;
  if (pw < kPanelMin) return;
  const int clamped = qBound(kPanelMin, pw, kPanelMax);
  if (clamped == panelWidth_) return;
  panelWidth_ = clamped;
  QSettings st;
  const QString key = edge_ == Edge::Left ? QStringLiteral("ideSideRail/leftWidth")
                                          : QStringLiteral("ideSideRail/rightWidth");
  st.setValue(key, panelWidth_);
}

int IdeSideRail::indexOfId(const QString& id) const {
  return idIndex_.value(id, -1);
}

void IdeSideRail::applyExpandedUi() {
  if (!railActive_) return;
  const int idx = indexOfId(expandedId_);
  const bool open = idx >= 0;
  syncingWidth_ = true;
  if (panel_) {
    if (open) {
      panel_->setMinimumWidth(kPanelMin);
      panel_->setMaximumWidth(16777215);
      panel_->show();
      if (stack_) stack_->setCurrentIndex(idx);
    } else {
      panel_->hide();
    }
  }
  for (int i = 0; i < tools_.size(); ++i) {
    Tool& t = tools_[i];
    const bool on = open && i == idx;
    if (t.button) t.button->setChecked(on);
    if (t.action) {
      const bool b = t.action->blockSignals(true);
      t.action->setChecked(on);
      t.action->blockSignals(b);
    }
  }
  if (open) {
    setMinimumWidth(kStripW + kPanelMin);
    setMaximumWidth(kStripW + kPanelMax);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
  } else {
    setMinimumWidth(kStripW);
    setMaximumWidth(kStripW);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
  }
  syncingWidth_ = false;
  updateGeometry();
}
