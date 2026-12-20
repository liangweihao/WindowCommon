#include "pages/InspectModePage.h"

#include <WindowCommon/wc_pe.h>

#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

InspectModePage::InspectModePage(QWidget* parent) : QWidget(parent) {
  auto* root = new QVBoxLayout(this);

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
  auto* emptyHint = new QLabel(QStringLiteral("打开一个 PE，看区段和导出。"), emptyHost_);
  emptyHint->setWordWrap(true);
  emptyHint->setAlignment(Qt::AlignCenter);
  auto* emptyLoad = new QPushButton(QStringLiteral("加载 PE"), emptyHost_);
  connect(emptyLoad, &QPushButton::clicked, this, &InspectModePage::loadPeRequested);
  emptyLay->addWidget(emptyTitle);
  emptyLay->addWidget(emptyHint);
  emptyLay->addSpacing(12);
  emptyLay->addWidget(emptyLoad, 0, Qt::AlignCenter);
  root->addWidget(emptyHost_, 1);

  peView_ = new QPlainTextEdit(this);
  peView_->setReadOnly(true);
  peView_->hide();
  root->addWidget(peView_, 1);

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
  if (!peView_) return;
  peView_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(peView_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
    QMenu menu(this);
    auto* load = menu.addAction(QStringLiteral("加载 PE…"));
    auto* follow = menu.addAction(QStringLiteral("跟到入口"));
    follow->setToolTip(QStringLiteral("反汇跟到这份 PE 在当前进程里的入口"));
    menu.addSeparator();
    auto* copy = menu.addAction(QStringLiteral("复制全部"));
    auto* copySel = menu.addAction(QStringLiteral("复制选中"));
    copySel->setEnabled(peView_->textCursor().hasSelection());
    QAction* chosen = menu.exec(peView_->mapToGlobal(pos));
    if (!chosen) return;
    if (chosen == load) {
      emit loadPeRequested();
    } else if (chosen == follow) {
      emit followPeEntryRequested();
    } else if (chosen == copy) {
      QApplication::clipboard()->setText(peView_->toPlainText());
    } else if (chosen == copySel) {
      QApplication::clipboard()->setText(peView_->textCursor().selectedText());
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
    pathBtn_->setStyleSheet(QStringLiteral("color: palette(mid);"));
    pathBtn_->setEnabled(true);
    pathBtn_->setToolTip(QStringLiteral("本壳还没接通路径追踪。"));
    apiBtn_->setText(QStringLiteral("API 时间线"));
    apiBtn_->setStyleSheet(QStringLiteral("color: palette(mid);"));
    apiBtn_->setEnabled(true);
    apiBtn_->setToolTip(QStringLiteral("本壳还没接通 API 时间线。"));
    apiHitStopChk_->setEnabled(false);
  }
  syncInspectMenuActions();
}

bool InspectModePage::apiHitStopEnabled() const {
  return apiHitStopChk_ && apiHitStopChk_->isChecked();
}

bool InspectModePage::loadPeFile(const QString& path, QString* errOut, int* sectionCount,
                                 int* exportCount, int* importCount) {
  if (path.isEmpty()) {
    const QString msg = QStringLiteral("路径为空");
    if (errOut) *errOut = msg;
    status_->setText(QStringLiteral("没选文件"));
    return false;
  }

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
    peView_->setPlainText(QStringLiteral("打不开这个 PE\n%1\n%2\n").arg(path, msg));
    showPeBody();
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
    status_->setText(QStringLiteral("打不开这个 PE"));
    loadedPeOk_ = false;
    loadedPePath_.clear();
    loadedEntryRva_ = 0;
    return false;
  }

  char sections[12288];
  const int sectionN = wc_pe_format_sections(pathBytes.constData(), sections, sizeof(sections));
  if (sectionCount) *sectionCount = sectionN;
  QString body = QStringLiteral("%1\n%2\n").arg(path, QString::fromUtf8(summary));
  if (sectionN < 0) {
    body += QStringLiteral("区段读不出来\n");
  } else {
    body += QString::fromUtf8(sections);
  }
  char exports[16384];
  const int exportN = wc_pe_format_exports(pathBytes.constData(), exports, sizeof(exports));
  if (exportCount) *exportCount = exportN;
  body += QStringLiteral("\n导出\n");
  if (exportN < 0) {
    body += QStringLiteral("导出读不出来\n");
  } else {
    body += QString::fromUtf8(exports);
  }
  char imports[16384];
  const int importN = wc_pe_format_imports(pathBytes.constData(), imports, sizeof(imports));
  if (importCount) *importCount = importN;
  body += QStringLiteral("\n导入\n");
  if (importN < 0) {
    body += QStringLiteral("导入读不出来\n");
  } else {
    body += QString::fromUtf8(imports);
  }
  setPeText(body);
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
  peView_->setPlainText(text);
  showPeBody();
}

void InspectModePage::showPeBody() {
  if (emptyHost_) emptyHost_->hide();
  if (peView_) peView_->show();
}
