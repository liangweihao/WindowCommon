#include "pages/InspectModePage.h"

#include "theme/CoderNightTheme.h"

#include <WindowCommon/wc_pe.h>

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QRegularExpression>
#include <QSizePolicy>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QToolTip>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

namespace {

QLabel* makeInfoValue(QWidget* parent) {
  auto* v = new QLabel(QStringLiteral("—"), parent);
  v->setTextInteractionFlags(Qt::TextSelectableByMouse);
  v->setWordWrap(true);
  return v;
}

QStringList nonEmptyLines(const QString& text) {
  QStringList out;
  for (const QString& raw : text.split(QLatin1Char('\n'))) {
    const QString line = raw.trimmed();
    if (line.isEmpty()) continue;
    out.append(line);
  }
  return out;
}

bool isPlaceholderLine(const QString& line) {
  return line.contains(QStringLiteral("没有区段")) || line.contains(QStringLiteral("没有导出")) ||
         line.contains(QStringLiteral("没有导入")) || line.contains(QStringLiteral("没列全")) ||
         line.contains(QStringLiteral("读不出来"));
}

QColor colorForSectionName(const QString& name) {
  const QString n = name.toLower();
  if (n.contains(QStringLiteral("text")) || n.contains(QStringLiteral("code")))
    return CoderNight::functionWarm();
  if (n.contains(QStringLiteral("rdata")) || n.contains(QStringLiteral("edata")) ||
      n.contains(QStringLiteral("idata")) || n.contains(QStringLiteral("didat")))
    return CoderNight::fieldCyan();
  if (n.contains(QStringLiteral("data")) || n.contains(QStringLiteral("bss")))
    return CoderNight::parameterGold();
  if (n.contains(QStringLiteral("rsrc")) || n.contains(QStringLiteral("resource")))
    return CoderNight::annotationYellow();
  if (n.contains(QStringLiteral("reloc"))) return CoderNight::retPink();
  if (n.contains(QStringLiteral("tls"))) return CoderNight::jccBlue();
  if (n.contains(QStringLiteral("pdata")) || n.contains(QStringLiteral("xdata")))
    return CoderNight::keyword();
  return CoderNight::numberPurple();
}

QString roleForSectionName(const QString& name) {
  const QString n = name.toLower();
  if (n.contains(QStringLiteral("text")) || n.contains(QStringLiteral("code")))
    return QStringLiteral("可执行代码");
  if (n.contains(QStringLiteral("rdata"))) return QStringLiteral("只读数据 / 常量");
  if (n.contains(QStringLiteral("edata"))) return QStringLiteral("导出表相关");
  if (n.contains(QStringLiteral("idata")) || n.contains(QStringLiteral("didat")))
    return QStringLiteral("导入表 / IAT");
  if (n.contains(QStringLiteral("data")) || n.contains(QStringLiteral("bss")))
    return QStringLiteral("可写数据");
  if (n.contains(QStringLiteral("rsrc"))) return QStringLiteral("资源（图标/对话框等）");
  if (n.contains(QStringLiteral("reloc"))) return QStringLiteral("重定位");
  if (n.contains(QStringLiteral("tls"))) return QStringLiteral("TLS");
  if (n.contains(QStringLiteral("pdata")) || n.contains(QStringLiteral("xdata")))
    return QStringLiteral("异常 / 展开信息");
  return QStringLiteral("区段");
}

}  // namespace

/** 检视 · PE 映像横向色块条（按 RVA 比例；点选看详情）。 */
class PeLayoutStrip : public QWidget {
 public:
  struct Region {
    QString name;
    QString role;
    quint32 rva = 0;
    quint32 vsize = 0;
    quint32 rawSize = 0;
    QColor color;
    bool isGap = false;
    bool isHeader = false;
  };

  explicit PeLayoutStrip(QWidget* parent = nullptr) : QWidget(parent) {
    setMinimumHeight(44);
    setMaximumHeight(56);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
  }

  std::function<void(int index)> onSelected;

  void clearRegions() {
    regions_.clear();
    selected_ = -1;
    imageSize_ = 0;
    entryRva_ = 0;
    update();
  }

  void setLayout(quint32 imageSize, quint32 entryRva, const QVector<Region>& regions) {
    imageSize_ = imageSize == 0 ? 1u : imageSize;
    entryRva_ = entryRva;
    regions_ = regions;
    selected_ = regions_.isEmpty() ? -1 : 0;
    update();
    if (onSelected && selected_ >= 0) onSelected(selected_);
  }

  int selectedIndex() const { return selected_; }
  const Region* selectedRegion() const {
    if (selected_ < 0 || selected_ >= regions_.size()) return nullptr;
    return &regions_.at(selected_);
  }
  const QVector<Region>& regions() const { return regions_; }

 protected:
  void paintEvent(QPaintEvent*) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, false);
    const QRectF r = QRectF(rect()).adjusted(1, 6, -1, -10);
    p.fillRect(rect(), CoderNight::panelBg());
    p.setPen(CoderNight::border());
    p.drawRect(r.toRect());

    if (regions_.isEmpty() || imageSize_ == 0) {
      p.setPen(CoderNight::fgDim());
      p.drawText(r.toRect(), Qt::AlignCenter, QStringLiteral("加载 PE 后显示映像布局"));
      return;
    }

    for (int i = 0; i < regions_.size(); ++i) {
      const Region& g = regions_.at(i);
      if (g.vsize == 0) continue;
      const qreal x0 = r.left() + (qreal(g.rva) / qreal(imageSize_)) * r.width();
      const qreal x1 =
          r.left() + (qreal(qMin(g.rva + g.vsize, imageSize_)) / qreal(imageSize_)) * r.width();
      QRectF br(x0, r.top(), qMax<qreal>(2.0, x1 - x0), r.height());
      QColor c = g.color;
      if (g.isGap) c = CoderNight::rowBg();
      p.fillRect(br, c);
      if (i == selected_) {
        p.setPen(QPen(CoderNight::cipFg(), 2));
        p.drawRect(br.adjusted(0.5, 0.5, -0.5, -0.5));
      }
      if (br.width() >= 28 && !g.isGap) {
        p.setPen(CoderNight::editorBg().lightness() > 128 ? QColor(20, 20, 20)
                                                         : CoderNight::fg());
        // 暗底用亮字
        p.setPen(CoderNight::fg());
        QFont f = font();
        f.setPointSize(qMax(8, f.pointSize() - 1));
        p.setFont(f);
        p.drawText(br.adjusted(2, 0, -2, 0), Qt::AlignCenter,
                   QFontMetrics(f).elidedText(g.name, Qt::ElideRight, int(br.width()) - 4));
      }
    }

    if (entryRva_ > 0 && entryRva_ < imageSize_) {
      const qreal ex = r.left() + (qreal(entryRva_) / qreal(imageSize_)) * r.width();
      p.setPen(QPen(CoderNight::cipFg(), 2));
      p.drawLine(QPointF(ex, r.top() - 4), QPointF(ex, r.bottom() + 4));
    }

    // 底标尺
    p.setPen(CoderNight::fgDim());
    QFont f = font();
    f.setPointSize(qMax(7, f.pointSize() - 2));
    p.setFont(f);
    p.drawText(QRectF(r.left(), r.bottom() + 1, 80, 10), Qt::AlignLeft | Qt::AlignVCenter,
               QStringLiteral("RVA 0"));
    p.drawText(QRectF(r.right() - 100, r.bottom() + 1, 100, 10), Qt::AlignRight | Qt::AlignVCenter,
               QStringLiteral("0x%1").arg(imageSize_, 0, 16).toUpper());
  }

  void mousePressEvent(QMouseEvent* ev) override {
    const int idx = hitIndex(ev->pos());
    if (idx < 0) return;
    selected_ = idx;
    update();
    if (onSelected) onSelected(idx);
  }

  void mouseMoveEvent(QMouseEvent* ev) override {
    const int idx = hitIndex(ev->pos());
    if (idx < 0 || idx >= regions_.size()) {
      QToolTip::hideText();
      return;
    }
    const Region& g = regions_.at(idx);
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const QPoint tipPos = ev->globalPosition().toPoint();
#else
    const QPoint tipPos = ev->globalPos();
#endif
    QToolTip::showText(
        tipPos,
        QStringLiteral("%1\n%2\nRVA 0x%3 · 虚大小 0x%4 · 文件 0x%5")
            .arg(g.name, g.role, QString::number(g.rva, 16).toUpper(),
                 QString::number(g.vsize, 16).toUpper(),
                 QString::number(g.rawSize, 16).toUpper()),
        this);
  }

 private:
  int hitIndex(const QPoint& pt) const {
    const QRectF r = QRectF(rect()).adjusted(1, 6, -1, -10);
    if (!r.contains(pt) || imageSize_ == 0) return -1;
    const qreal t = (qreal(pt.x()) - r.left()) / r.width();
    const quint32 rva = quint32(qBound(0.0, t, 1.0) * imageSize_);
    for (int i = 0; i < regions_.size(); ++i) {
      const Region& g = regions_.at(i);
      if (rva >= g.rva && rva < g.rva + qMax(1u, g.vsize)) return i;
    }
    return -1;
  }

  QVector<Region> regions_;
  quint32 imageSize_ = 0;
  quint32 entryRva_ = 0;
  int selected_ = -1;
};

InspectModePage::InspectModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);
  root->setContentsMargins(6, 6, 6, 6);

  hostBanner_ = new QLabel(this);
  hostBanner_->hide();

  loadPeBtn_ = new QPushButton(QStringLiteral("加载 PE"), this);
  followEntryBtn_ = new QPushButton(QStringLiteral("跟到入口"), this);
  followEntryBtn_->setToolTip(QStringLiteral("反汇跟到这份 PE 在当前进程里的入口"));
  connect(followEntryBtn_, &QPushButton::clicked, this, &InspectModePage::followPeEntryRequested);
  pathBtn_ = new QPushButton(this);
  apiBtn_ = new QPushButton(this);
  apiHitStopChk_ = new QCheckBox(QStringLiteral("命中 API 就停住"), this);
  apiHitStopChk_->setChecked(true);
  apiHitStopChk_->setToolTip(QStringLiteral("勾选后，命中监视的 API 会停住调试"));
  connect(apiHitStopChk_, &QCheckBox::toggled, this, &InspectModePage::apiHitStopChanged);

  emptyHost_ = new QWidget(this);
  auto* emptyLay = new QVBoxLayout(emptyHost_);
  emptyLay->setAlignment(Qt::AlignCenter);
  auto* emptyTitle = new QLabel(QStringLiteral("检视"), emptyHost_);
  emptyTitle->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 600;"));
  emptyTitle->setAlignment(Qt::AlignCenter);
  auto* emptyHint =
      new QLabel(QStringLiteral("打开一个 PE：横向映像色块、基础信息、区段 / 导出 / 导入（可搜索）。"),
                 emptyHost_);
  emptyHint->setWordWrap(true);
  emptyHint->setAlignment(Qt::AlignCenter);
  auto* emptyLoad = new QPushButton(QStringLiteral("加载 PE"), emptyHost_);
  connect(emptyLoad, &QPushButton::clicked, this, &InspectModePage::loadPeRequested);
  emptyLay->addWidget(emptyTitle);
  emptyLay->addWidget(emptyHint);
  emptyLay->addSpacing(12);
  emptyLay->addWidget(emptyLoad, 0, Qt::AlignCenter);
  root->addWidget(emptyHost_, 1);

  peBody_ = new QWidget(this);
  peBody_->hide();
  auto* bodyLay = new QVBoxLayout(peBody_);
  bodyLay->setContentsMargins(0, 0, 0, 0);
  bodyLay->setSpacing(8);

  pathLabel_ = new QLabel(peBody_);
  pathLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  pathLabel_->setWordWrap(true);
  bodyLay->addWidget(pathLabel_);

  auto* searchRow = new QHBoxLayout();
  searchEdit_ = new QLineEdit(peBody_);
  searchEdit_->setPlaceholderText(QStringLiteral("搜索区段 / 导出 / 导入 DLL 或函数…"));
  searchEdit_->setClearButtonEnabled(true);
  filterHint_ = new QLabel(peBody_);
  CoderNight::applyTipStyle(filterHint_);
  searchRow->addWidget(searchEdit_, 1);
  searchRow->addWidget(filterHint_);
  bodyLay->addLayout(searchRow);
  connect(searchEdit_, &QLineEdit::textChanged, this, [this](const QString&) { applySearchFilter(); });

  auto* infoTitle = new QLabel(QStringLiteral("基础信息"), peBody_);
  infoTitle->setStyleSheet(QStringLiteral("font-weight: 600;"));
  bodyLay->addWidget(infoTitle);

  infoHost_ = new QWidget(peBody_);
  infoForm_ = new QFormLayout(infoHost_);
  infoForm_->setContentsMargins(0, 0, 0, 0);
  infoForm_->setHorizontalSpacing(16);
  infoForm_->setVerticalSpacing(4);
  infoForm_->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
  auto addInfo = [this](const QString& key) {
    auto* lab = new QLabel(key, infoHost_);
    CoderNight::applyTipStyle(lab);
    auto* val = makeInfoValue(infoHost_);
    infoForm_->addRow(lab, val);
    infoValueLabels_.append(val);
  };
  addInfo(QStringLiteral("架构"));
  addInfo(QStringLiteral("Machine"));
  addInfo(QStringLiteral("入口 RVA"));
  addInfo(QStringLiteral("首选基址"));
  addInfo(QStringLiteral("映像大小"));
  addInfo(QStringLiteral("头大小"));
  addInfo(QStringLiteral("区段数"));
  addInfo(QStringLiteral("导入 DLL 数"));
  bodyLay->addWidget(infoHost_);

  peMapTitle_ = new QLabel(QStringLiteral("映像布局（横向色块 · 点一块看详情）"), peBody_);
  peMapTitle_->setStyleSheet(QStringLiteral("font-weight: 600;"));
  bodyLay->addWidget(peMapTitle_);

  peMapLegend_ = new QLabel(peBody_);
  peMapLegend_->setWordWrap(true);
  CoderNight::applyTipStyle(peMapLegend_);
  peMapLegend_->setText(
      QStringLiteral("色块含义：暖=代码(.text) · 青=只读/导入导出 · 金=数据 · 黄=资源 · 粉=重定位 · "
                     "竖线=入口。空隙=区段之间空洞。"));
  bodyLay->addWidget(peMapLegend_);

  peMapStrip_ = new PeLayoutStrip(peBody_);
  bodyLay->addWidget(peMapStrip_);

  peMapDetail_ = new QLabel(peBody_);
  peMapDetail_->setWordWrap(true);
  peMapDetail_->setTextInteractionFlags(Qt::TextSelectableByMouse);
  peMapDetail_->setMinimumHeight(52);
  peMapDetail_->setStyleSheet(
      QStringLiteral("QLabel { background: %1; color: %2; border: 1px solid %3; padding: 6px; }")
          .arg(CoderNight::editorBg().name(), CoderNight::fg().name(),
               CoderNight::border().name()));
  peMapDetail_->setText(QStringLiteral("点上方色块，这里显示更详细的信息。"));
  bodyLay->addWidget(peMapDetail_);

  peMapStrip_->onSelected = [this](int idx) {
    if (!peMapStrip_ || !peMapDetail_) return;
    const auto& regs = peMapStrip_->regions();
    if (idx < 0 || idx >= regs.size()) return;
    const auto& g = regs.at(idx);
    peMapDetail_->setTextFormat(Qt::RichText);
    peMapDetail_->setText(
        QStringLiteral("<b>%1</b> · %2<br>"
                       "RVA <code>0x%3</code> · 结束 <code>0x%4</code><br>"
                       "虚大小 <code>0x%5</code>（%6 字节）· 文件原始 <code>0x%7</code>（%8 字节）"
                       "%9")
            .arg(g.name.toHtmlEscaped(), g.role.toHtmlEscaped(),
                 QString::number(g.rva, 16).toUpper(),
                 QString::number(g.rva + g.vsize, 16).toUpper(),
                 QString::number(g.vsize, 16).toUpper())
            .arg(g.vsize)
            .arg(QString::number(g.rawSize, 16).toUpper())
            .arg(g.rawSize)
            .arg(g.isHeader ? QStringLiteral("<br>PE 头（DOS / NT / 可选头 / 区段表）")
                            : (g.isGap ? QStringLiteral("<br>区段之间的空洞（映像里未必落文件）")
                                       : QString())));
    // 同步树：选中同名区段
    if (secRoot_ && !g.isGap && !g.isHeader) {
      for (int i = 0; i < secRoot_->childCount(); ++i) {
        QTreeWidgetItem* it = secRoot_->child(i);
        if (it && it->text(0).compare(g.name, Qt::CaseInsensitive) == 0) {
          peTree_->setCurrentItem(it);
          peTree_->scrollToItem(it);
          break;
        }
      }
    }
  };

  peTree_ = new QTreeWidget(peBody_);
  peTree_->setColumnCount(2);
  peTree_->setHeaderLabels({QStringLiteral("分类 / 名称"), QStringLiteral("说明")});
  peTree_->setUniformRowHeights(true);
  peTree_->setAnimated(true);
  peTree_->setRootIsDecorated(true);
  peTree_->setAlternatingRowColors(true);
  peTree_->setSelectionMode(QAbstractItemView::ExtendedSelection);
  peTree_->header()->setStretchLastSection(true);
  peTree_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  bodyLay->addWidget(peTree_, 1);

  root->addWidget(peBody_, 1);

  status_ = new QLabel(this);
  status_->hide();

  connect(loadPeBtn_, &QPushButton::clicked, this, &InspectModePage::loadPeRequested);
  connect(pathBtn_, &QPushButton::clicked, this, [this]() {
    if (!hostReady_) {
      emit greyCapabilityClicked(QStringLiteral("W-02"), QStringLiteral("Path 追踪"));
      return;
    }
    emit pathHostActionRequested();
  });
  connect(apiBtn_, &QPushButton::clicked, this, [this]() {
    if (!hostReady_) {
      emit greyCapabilityClicked(QStringLiteral("W-03"), QStringLiteral("API 时间线"));
      return;
    }
    emit apiHostActionRequested();
  });

  hidePageCommandChrome();
  setupObjectContextMenus();
  refreshHostChrome();
}

void InspectModePage::hidePageCommandChrome() {
  hiddenChromeHost_ = new QWidget(this);
  hiddenChromeHost_->hide();
  loadPeBtn_->setParent(hiddenChromeHost_);
  followEntryBtn_->setParent(hiddenChromeHost_);
  pathBtn_->setParent(hiddenChromeHost_);
  apiBtn_->setParent(hiddenChromeHost_);
  apiHitStopChk_->setParent(hiddenChromeHost_);
  loadPeBtn_->hide();
  followEntryBtn_->hide();
  pathBtn_->hide();
  apiBtn_->hide();
  apiHitStopChk_->hide();
}

void InspectModePage::setupObjectContextMenus() {
  if (!peTree_) return;
  peTree_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(peTree_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
    QMenu menu(this);
    auto* load = menu.addAction(QStringLiteral("加载 PE…"));
    auto* follow = menu.addAction(QStringLiteral("跟到入口"));
    follow->setToolTip(QStringLiteral("反汇跟到这份 PE 在当前进程里的入口"));
    menu.addSeparator();
    auto* copy = menu.addAction(QStringLiteral("复制全部（纯文本）"));
    auto* copySel = menu.addAction(QStringLiteral("复制选中行"));
    copySel->setEnabled(!peTree_->selectedItems().isEmpty());
    QAction* chosen = menu.exec(peTree_->mapToGlobal(pos));
    if (!chosen) return;
    if (chosen == load) {
      emit loadPeRequested();
    } else if (chosen == follow) {
      emit followPeEntryRequested();
    } else if (chosen == copy) {
      QApplication::clipboard()->setText(dumpPlainText());
    } else if (chosen == copySel) {
      QStringList lines;
      for (QTreeWidgetItem* it : peTree_->selectedItems()) {
        if (!it) continue;
        const QString a = it->text(0).trimmed();
        const QString b = it->text(1).trimmed();
        lines.append(b.isEmpty() ? a : QStringLiteral("%1  %2").arg(a, b));
      }
      QApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
    }
  });
}

void InspectModePage::populateTopMenus(QMenu* inspectMenu) {
  inspectMenu_ = inspectMenu;
  if (!inspectMenu) return;
  inspectMenu->clear();

  auto addBtn = [inspectMenu](QPushButton* btn) {
    if (!btn) return;
    QAction* act = inspectMenu->addAction(btn->text());
    act->setToolTip(btn->toolTip());
    act->setEnabled(btn->isEnabled());
    QObject::connect(act, &QAction::triggered, btn, &QPushButton::click);
    QObject::connect(inspectMenu, &QMenu::aboutToShow, act, [act, btn]() {
      if (!btn) return;
      act->setText(btn->text());
      act->setToolTip(btn->toolTip());
      act->setEnabled(btn->isEnabled());
    });
  };

  addBtn(loadPeBtn_);
  addBtn(followEntryBtn_);
  inspectMenu->addSeparator();
  addBtn(pathBtn_);
  addBtn(apiBtn_);
  inspectMenu->addSeparator();
  apiHitStopAct_ = inspectMenu->addAction(QStringLiteral("命中 API 就停住"));
  apiHitStopAct_->setCheckable(true);
  apiHitStopAct_->setChecked(apiHitStopChk_ && apiHitStopChk_->isChecked());
  apiHitStopAct_->setToolTip(apiHitStopChk_ ? apiHitStopChk_->toolTip() : QString());
  apiHitStopAct_->setEnabled(apiHitStopChk_ && apiHitStopChk_->isEnabled());
  connect(apiHitStopAct_, &QAction::toggled, this, [this](bool on) {
    if (apiHitStopChk_ && apiHitStopChk_->isChecked() != on) apiHitStopChk_->setChecked(on);
  });
  connect(apiHitStopChk_, &QCheckBox::toggled, this, [this](bool on) {
    if (apiHitStopAct_ && apiHitStopAct_->isChecked() != on) apiHitStopAct_->setChecked(on);
  });
  connect(inspectMenu, &QMenu::aboutToShow, this, &InspectModePage::syncInspectMenuActions);
}

void InspectModePage::syncInspectMenuActions() {
  if (apiHitStopAct_ && apiHitStopChk_) {
    apiHitStopAct_->setChecked(apiHitStopChk_->isChecked());
    apiHitStopAct_->setEnabled(apiHitStopChk_->isEnabled());
    apiHitStopAct_->setToolTip(apiHitStopChk_->toolTip());
  }
}

void InspectModePage::setHostReady(bool ready) {
  if (hostReady_ == ready) {
    refreshHostChrome();
    return;
  }
  hostReady_ = ready;
  refreshHostChrome();
}

void InspectModePage::refreshHostChrome() {
  if (hostBanner_) hostBanner_->hide();
  if (hostReady_) {
    pathBtn_->setText(QStringLiteral("Path 追踪"));
    pathBtn_->setStyleSheet(QString());
    pathBtn_->setEnabled(true);
    pathBtn_->setToolTip(QStringLiteral("打开路径追踪面板。步过/继续仍用手点。"));
    apiBtn_->setText(QStringLiteral("API 时间线"));
    apiBtn_->setStyleSheet(QString());
    apiBtn_->setEnabled(true);
    apiBtn_->setToolTip(QStringLiteral("看已监视的 API。可配合「命中 API 就停住」。"));
    apiHitStopChk_->setEnabled(true);
  } else {
    pathBtn_->setText(QStringLiteral("Path 追踪"));
    CoderNight::applyTipStyle(pathBtn_);
    pathBtn_->setEnabled(true);
    pathBtn_->setToolTip(QStringLiteral("本壳还没接通路径追踪。"));
    apiBtn_->setText(QStringLiteral("API 时间线"));
    CoderNight::applyTipStyle(apiBtn_);
    apiBtn_->setEnabled(true);
    apiBtn_->setToolTip(QStringLiteral("本壳还没接通 API 时间线。"));
    apiHitStopChk_->setEnabled(false);
  }
  syncInspectMenuActions();
}

bool InspectModePage::apiHitStopEnabled() const {
  return apiHitStopChk_ && apiHitStopChk_->isChecked();
}

void InspectModePage::clearPeUi() {
  if (searchEdit_) searchEdit_->clear();
  if (filterHint_) filterHint_->clear();
  for (QLabel* v : infoValueLabels_) {
    if (v) v->setText(QStringLiteral("—"));
  }
  clearPeLayoutMap();
  if (peTree_) peTree_->clear();
  secRoot_ = nullptr;
  expRoot_ = nullptr;
  impRoot_ = nullptr;
}

void InspectModePage::clearPeLayoutMap() {
  if (peMapStrip_) peMapStrip_->clearRegions();
  if (peMapDetail_) {
    peMapDetail_->setTextFormat(Qt::PlainText);
    peMapDetail_->setText(QStringLiteral("点上方色块，这里显示更详细的信息。"));
  }
}

void InspectModePage::fillPeLayoutMap(const WC_PeInfo& info, const QString& sectionsText) {
  if (!peMapStrip_) return;
  QVector<PeLayoutStrip::Region> regs;
  const quint32 imageSize = info.size_of_image == 0 ? 1u : info.size_of_image;
  const quint32 headerSize = qMin(info.size_of_headers == 0 ? 0x200u : info.size_of_headers, imageSize);

  {
    PeLayoutStrip::Region h;
    h.name = QStringLiteral("PE头");
    h.role = QStringLiteral("DOS / NT / 可选头 / 区段表");
    h.rva = 0;
    h.vsize = headerSize;
    h.rawSize = headerSize;
    h.color = CoderNight::disabled();
    h.isHeader = true;
    regs.push_back(h);
  }

  struct Sec {
    QString name;
    quint32 rva = 0;
    quint32 vsize = 0;
    quint32 raw = 0;
  };
  QVector<Sec> secs;
  for (const QString& line : nonEmptyLines(sectionsText)) {
    if (isPlaceholderLine(line)) continue;
    // ".text  RVA 0x…  虚大小 0x…  文件 0x…"
    const int cut = line.indexOf(QStringLiteral("  RVA "));
    if (cut <= 0) continue;
    Sec s;
    s.name = line.left(cut).trimmed();
    const QString rest = line.mid(cut);
    QRegularExpression rx(
        QStringLiteral(R"(RVA\s+0x([0-9A-Fa-f]+)\s+虚大小\s+0x([0-9A-Fa-f]+)\s+文件\s+0x([0-9A-Fa-f]+))"));
    const auto m = rx.match(rest);
    if (!m.hasMatch()) continue;
    bool ok1 = false, ok2 = false, ok3 = false;
    s.rva = m.captured(1).toUInt(&ok1, 16);
    s.vsize = m.captured(2).toUInt(&ok2, 16);
    s.raw = m.captured(3).toUInt(&ok3, 16);
    if (!ok1 || !ok2) continue;
    if (s.vsize == 0) s.vsize = 1;
    secs.push_back(s);
  }
  std::sort(secs.begin(), secs.end(),
            [](const Sec& a, const Sec& b) { return a.rva < b.rva; });

  quint32 cursor = headerSize;
  for (const Sec& s : secs) {
    if (s.rva > cursor) {
      PeLayoutStrip::Region gap;
      gap.name = QStringLiteral("空洞");
      gap.role = QStringLiteral("区段之间未覆盖");
      gap.rva = cursor;
      gap.vsize = s.rva - cursor;
      gap.color = CoderNight::rowBg();
      gap.isGap = true;
      regs.push_back(gap);
    }
    PeLayoutStrip::Region r;
    r.name = s.name;
    r.role = roleForSectionName(s.name);
    r.rva = s.rva;
    r.vsize = s.vsize;
    r.rawSize = s.raw;
    r.color = colorForSectionName(s.name);
    regs.push_back(r);
    cursor = qMax(cursor, s.rva + s.vsize);
  }
  if (cursor < imageSize) {
    PeLayoutStrip::Region gap;
    gap.name = QStringLiteral("尾部");
    gap.role = QStringLiteral("映像末尾未标区段");
    gap.rva = cursor;
    gap.vsize = imageSize - cursor;
    gap.color = CoderNight::rowBg();
    gap.isGap = true;
    regs.push_back(gap);
  }

  peMapStrip_->setLayout(imageSize, info.entry_point_rva, regs);
}

void InspectModePage::fillBasicInfo(const WC_PeInfo& info, const QString& path) {
  if (pathLabel_) pathLabel_->setText(path);
  if (infoValueLabels_.size() < 8) return;
  infoValueLabels_[0]->setText(info.is_64bit ? QStringLiteral("PE32+") : QStringLiteral("PE32"));
  infoValueLabels_[1]->setText(QStringLiteral("0x%1").arg(info.machine, 4, 16, QLatin1Char('0')).toUpper());
  infoValueLabels_[2]->setText(
      QStringLiteral("0x%1").arg(info.entry_point_rva, 0, 16).toUpper());
  infoValueLabels_[3]->setText(
      QStringLiteral("0x%1").arg(info.image_base, 0, 16).toUpper());
  infoValueLabels_[4]->setText(
      QStringLiteral("0x%1").arg(info.size_of_image, 0, 16).toUpper());
  infoValueLabels_[5]->setText(
      QStringLiteral("0x%1").arg(info.size_of_headers, 0, 16).toUpper());
  infoValueLabels_[6]->setText(QString::number(info.number_of_sections));
  infoValueLabels_[7]->setText(QString::number(info.import_dll_count));
}

void InspectModePage::fillBasicInfoError(const QString& path, const QString& msg) {
  if (pathLabel_) pathLabel_->setText(path);
  for (QLabel* v : infoValueLabels_) {
    if (v) v->setText(QStringLiteral("—"));
  }
  if (!infoValueLabels_.isEmpty() && infoValueLabels_[0]) {
    infoValueLabels_[0]->setText(msg);
  }
}

void InspectModePage::rebuildTreeFromBuffers(const QString& sectionsText, int sectionN,
                                             const QString& exportsText, int exportN,
                                             const QString& importsText, int importN) {
  if (!peTree_) return;
  peTree_->clear();

  secRoot_ = new QTreeWidgetItem(peTree_,
                                 {QStringLiteral("区段"),
                                  sectionN < 0 ? QStringLiteral("读不出来")
                                               : QStringLiteral("%1 个").arg(qMax(0, sectionN))});
  secRoot_->setFirstColumnSpanned(false);
  if (sectionN < 0) {
    new QTreeWidgetItem(secRoot_, {QStringLiteral("区段读不出来"), QString()});
  } else if (sectionN == 0) {
    new QTreeWidgetItem(secRoot_, {QStringLiteral("这个 PE 没有区段"), QString()});
  } else {
    for (const QString& line : nonEmptyLines(sectionsText)) {
      if (isPlaceholderLine(line)) {
        new QTreeWidgetItem(secRoot_, {line, QString()});
        continue;
      }
      // ".text  RVA 0x…  虚大小 0x…  文件 0x…"
      const int cut = line.indexOf(QStringLiteral("  RVA "));
      if (cut > 0) {
        new QTreeWidgetItem(secRoot_, {line.left(cut).trimmed(), line.mid(cut).trimmed()});
      } else {
        new QTreeWidgetItem(secRoot_, {line, QString()});
      }
    }
  }
  secRoot_->setExpanded(true);

  expRoot_ = new QTreeWidgetItem(peTree_,
                                 {QStringLiteral("导出"),
                                  exportN < 0 ? QStringLiteral("读不出来")
                                              : QStringLiteral("%1 个").arg(qMax(0, exportN))});
  if (exportN < 0) {
    new QTreeWidgetItem(expRoot_, {QStringLiteral("导出读不出来"), QString()});
  } else if (exportN == 0) {
    new QTreeWidgetItem(expRoot_, {QStringLiteral("这个 PE 没有导出"), QString()});
  } else {
    for (const QString& line : nonEmptyLines(exportsText)) {
      if (isPlaceholderLine(line)) {
        new QTreeWidgetItem(expRoot_, {line, QString()});
        continue;
      }
      int cut = line.indexOf(QStringLiteral("  RVA "));
      if (cut < 0) cut = line.indexOf(QStringLiteral("  VA "));
      if (cut < 0) cut = line.indexOf(QStringLiteral("  转发 "));
      if (cut > 0) {
        new QTreeWidgetItem(expRoot_, {line.left(cut).trimmed(), line.mid(cut).trimmed()});
      } else {
        new QTreeWidgetItem(expRoot_, {line, QString()});
      }
    }
  }
  expRoot_->setExpanded(exportN > 0 && exportN <= 40);

  impRoot_ = new QTreeWidgetItem(
      peTree_, {QStringLiteral("导入"),
                importN < 0 ? QStringLiteral("读不出来")
                            : QStringLiteral("%1 个函数").arg(qMax(0, importN))});
  if (importN < 0) {
    new QTreeWidgetItem(impRoot_, {QStringLiteral("导入读不出来"), QString()});
  } else if (importN == 0) {
    new QTreeWidgetItem(impRoot_, {QStringLiteral("这个 PE 没有导入"), QString()});
  } else {
    QTreeWidgetItem* dllItem = nullptr;
    int dllCount = 0;
    for (const QString& raw : importsText.split(QLatin1Char('\n'))) {
      if (raw.isEmpty()) continue;
      const QString trimmed = raw.trimmed();
      if (trimmed.isEmpty()) continue;
      if (isPlaceholderLine(trimmed)) {
        new QTreeWidgetItem(impRoot_, {trimmed, QString()});
        continue;
      }
      const bool indented = raw.startsWith(QLatin1String("  ")) || raw.startsWith(QLatin1Char('\t'));
      if (!indented) {
        // 导入 DLL 名统一小写（KERNEL32.dll → kernel32.dll）
        dllItem = new QTreeWidgetItem(impRoot_, {trimmed.toLower(), QStringLiteral("DLL")});
        dllItem->setExpanded(false);
        ++dllCount;
      } else if (dllItem) {
        new QTreeWidgetItem(dllItem, {trimmed, QStringLiteral("函数")});
      } else {
        new QTreeWidgetItem(impRoot_, {trimmed, QStringLiteral("函数")});
      }
    }
    if (dllCount > 0) {
      impRoot_->setText(1, QStringLiteral("%1 个 DLL · %2 个函数").arg(dllCount).arg(qMax(0, importN)));
    }
  }
  impRoot_->setExpanded(true);

  applySearchFilter();
}

void InspectModePage::setItemMatchVisible(QTreeWidgetItem* item, const QString& needle,
                                          bool* anyShown) {
  if (!item) return;
  if (needle.isEmpty()) {
    item->setHidden(false);
    for (int i = 0; i < item->childCount(); ++i) {
      setItemMatchVisible(item->child(i), needle, anyShown);
    }
    if (anyShown) *anyShown = true;
    return;
  }

  bool childShown = false;
  for (int i = 0; i < item->childCount(); ++i) {
    bool shown = false;
    setItemMatchVisible(item->child(i), needle, &shown);
    if (shown) childShown = true;
  }
  const QString hay = (item->text(0) + QLatin1Char(' ') + item->text(1)).toLower();
  const bool selfMatch = hay.contains(needle);
  const bool show = selfMatch || childShown;
  item->setHidden(!show);
  if (show && childShown && !selfMatch) item->setExpanded(true);
  if (anyShown && show) *anyShown = true;
}

void InspectModePage::applySearchFilter() {
  if (!peTree_ || !searchEdit_) return;
  const QString needle = searchEdit_->text().trimmed().toLower();
  int visibleLeaves = 0;
  for (int i = 0; i < peTree_->topLevelItemCount(); ++i) {
    QTreeWidgetItem* root = peTree_->topLevelItem(i);
    bool shown = false;
    setItemMatchVisible(root, needle, &shown);
    if (!shown) continue;
    // 统计可见叶子（粗略：可见且无可见子，或有可见子时只计可见子）
    std::function<void(QTreeWidgetItem*)> walk = [&](QTreeWidgetItem* it) {
      if (!it || it->isHidden()) return;
      int visChild = 0;
      for (int c = 0; c < it->childCount(); ++c) {
        if (it->child(c) && !it->child(c)->isHidden()) ++visChild;
      }
      if (visChild == 0) {
        if (it->parent()) ++visibleLeaves;
        return;
      }
      for (int c = 0; c < it->childCount(); ++c) walk(it->child(c));
    };
    walk(root);
  }
  if (filterHint_) {
    if (needle.isEmpty()) {
      filterHint_->clear();
    } else {
      filterHint_->setText(QStringLiteral("匹配约 %1 项").arg(visibleLeaves));
    }
  }
}

QString InspectModePage::dumpPlainText() const {
  QStringList lines;
  if (pathLabel_ && !pathLabel_->text().isEmpty()) lines << pathLabel_->text();
  if (infoForm_ && infoValueLabels_.size() >= 8) {
    lines << QStringLiteral("架构 %1").arg(infoValueLabels_[0]->text());
    lines << QStringLiteral("Machine %1").arg(infoValueLabels_[1]->text());
    lines << QStringLiteral("入口 RVA %1").arg(infoValueLabels_[2]->text());
    lines << QStringLiteral("首选基址 %1").arg(infoValueLabels_[3]->text());
    lines << QStringLiteral("映像大小 %1").arg(infoValueLabels_[4]->text());
    lines << QStringLiteral("头大小 %1").arg(infoValueLabels_[5]->text());
    lines << QStringLiteral("区段数 %1").arg(infoValueLabels_[6]->text());
    lines << QStringLiteral("导入 DLL 数 %1").arg(infoValueLabels_[7]->text());
  }
  std::function<void(QTreeWidgetItem*, int)> dump = [&](QTreeWidgetItem* it, int depth) {
    if (!it || it->isHidden()) return;
    const QString pad = QString(depth * 2, QLatin1Char(' '));
    const QString a = it->text(0).trimmed();
    const QString b = it->text(1).trimmed();
    lines << (b.isEmpty() ? pad + a : pad + a + QLatin1Char(' ') + b);
    for (int i = 0; i < it->childCount(); ++i) dump(it->child(i), depth + 1);
  };
  if (peTree_) {
    for (int i = 0; i < peTree_->topLevelItemCount(); ++i) dump(peTree_->topLevelItem(i), 0);
  }
  return lines.join(QLatin1Char('\n'));
}

bool InspectModePage::loadPeFile(const QString& path, QString* errOut, int* sectionCount,
                                 int* exportCount, int* importCount) {
  if (path.isEmpty()) {
    const QString msg = QStringLiteral("路径为空");
    if (errOut) *errOut = msg;
    status_->setText(QStringLiteral("没选文件"));
    return false;
  }

  clearPeUi();
  showPeBody();

  const QByteArray pathBytes = QFile::encodeName(path);
  WC_PeInfo info{};
  const WC_PeStatus st = wc_pe_parse_file(pathBytes.constData(), &info);
  if (st != WC_PE_OK) {
    QString msg = QString::fromUtf8(wc_pe_status_string(st));
    const char* detail = wc_pe_last_error();
    if (detail && detail[0] != '\0') {
      msg += QStringLiteral(" · %1").arg(QString::fromLocal8Bit(detail));
    }
    if (errOut) *errOut = msg;
    fillBasicInfoError(path, msg);
    if (peTree_) {
      auto* fail = new QTreeWidgetItem(peTree_, {QStringLiteral("打不开这个 PE"), msg});
      Q_UNUSED(fail);
    }
    status_->setText(QStringLiteral("打不开这个 PE"));
    loadedPeOk_ = false;
    loadedPePath_.clear();
    loadedEntryRva_ = 0;
    return false;
  }

  char summary[1024];
  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) {
    const QString msg = QStringLiteral("format_summary 失败");
    if (errOut) *errOut = msg;
    fillBasicInfoError(path, msg);
    status_->setText(QStringLiteral("打不开这个 PE"));
    loadedPeOk_ = false;
    loadedPePath_.clear();
    loadedEntryRva_ = 0;
    return false;
  }
  Q_UNUSED(summary);

  fillBasicInfo(info, path);

  char sections[12288];
  const int sectionN = wc_pe_format_sections(pathBytes.constData(), sections, sizeof(sections));
  if (sectionCount) *sectionCount = sectionN;

  char exports[16384];
  const int exportN = wc_pe_format_exports(pathBytes.constData(), exports, sizeof(exports));
  if (exportCount) *exportCount = exportN;

  char imports[16384];
  const int importN = wc_pe_format_imports(pathBytes.constData(), imports, sizeof(imports));
  if (importCount) *importCount = importN;

  rebuildTreeFromBuffers(QString::fromUtf8(sections), sectionN, QString::fromUtf8(exports),
                         exportN, QString::fromUtf8(imports), importN);
  fillPeLayoutMap(info, QString::fromUtf8(sections));

  status_->setText(sectionN == 0 ? QStringLiteral("这个 PE 没有区段")
                                 : QStringLiteral("已列出区段"));
  loadedPePath_ = path;
  loadedEntryRva_ = info.entry_point_rva;
  loadedPeOk_ = true;
  if (errOut) errOut->clear();
  return true;
}

bool InspectModePage::loadedPeEntry(QString* pathOut, quint32* entryRvaOut) const {
  if (!loadedPeOk_) return false;
  if (pathOut) *pathOut = loadedPePath_;
  if (entryRvaOut) *entryRvaOut = loadedEntryRva_;
  return true;
}

void InspectModePage::setPeText(const QString& text) {
  clearPeUi();
  showPeBody();
  if (pathLabel_) pathLabel_->setText(QStringLiteral("（原文）"));
  if (!peTree_) return;
  auto* root = new QTreeWidgetItem(peTree_, {QStringLiteral("原文"), QString()});
  for (const QString& line : text.split(QLatin1Char('\n'))) {
    if (line.isEmpty()) continue;
    new QTreeWidgetItem(root, {line, QString()});
  }
  root->setExpanded(true);
}

void InspectModePage::showPeBody() {
  if (emptyHost_) emptyHost_->hide();
  if (peBody_) peBody_->show();
}
