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
  hostBanner_->setWordWrap(true);
  hostBanner_->setStyleSheet(
      QStringLiteral("QLabel { background: #fff3cd; color: #664d03; padding: 8px; border: 1px solid #ffecb5; }"));
  root->addWidget(hostBanner_);

  loadPeBtn_ = new QPushButton(QStringLiteral("加载 PE 概览"), this);
  pathBtn_ = new QPushButton(this);
  apiBtn_ = new QPushButton(this);
  apiHitStopChk_ = new QCheckBox(QStringLiteral("API 命中闸停"), this);
  apiHitStopChk_->setChecked(true);
  apiHitStopChk_->setToolTip(
      QStringLiteral("勾选=命中停住点继续（V2）；取消=只记日志不停闸（D65 ★B，减假卡死）"));
  connect(apiHitStopChk_, &QCheckBox::toggled, this, &InspectModePage::apiHitStopChanged);

  // FB-Chrome：顶栏「检视」承载命令；页内不摆按钮墙
  peView_ = new QPlainTextEdit(this);
  peView_->setReadOnly(true);
  peView_->setPlainText(
      QStringLiteral("检视 W · PE 概览（W-01）\n用顶栏「检视」加载 PE / Path / API。\n"));
  root->addWidget(peView_, 1);

  status_ = new QLabel(QStringLiteral("W · 检视"), this);
  root->addWidget(status_);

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
  pathBtn_->setParent(hiddenChromeHost_);
  apiBtn_->setParent(hiddenChromeHost_);
  apiHitStopChk_->setParent(hiddenChromeHost_);
  loadPeBtn_->hide();
  pathBtn_->hide();
  apiBtn_->hide();
  apiHitStopChk_->hide();
}

void InspectModePage::setupObjectContextMenus() {
  if (!peView_) return;
  peView_->setContextMenuPolicy(Qt::CustomContextMenu);
  connect(peView_, &QWidget::customContextMenuRequested, this, [this](const QPoint& pos) {
    QMenu menu(this);
    auto* load = menu.addAction(QStringLiteral("加载 PE 概览…"));
    menu.addSeparator();
    auto* copy = menu.addAction(QStringLiteral("复制全部"));
    auto* copySel = menu.addAction(QStringLiteral("复制选中"));
    copySel->setEnabled(peView_->textCursor().hasSelection());
    QAction* chosen = menu.exec(peView_->mapToGlobal(pos));
    if (!chosen) return;
    if (chosen == load) {
      emit loadPeRequested();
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
  inspectMenu->addSeparator();
  addBtn(pathBtn_);
  addBtn(apiBtn_);
  inspectMenu->addSeparator();
  apiHitStopAct_ = inspectMenu->addAction(QStringLiteral("API 命中闸停"));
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
  if (hostReady_) {
    hostBanner_->setText(
        QStringLiteral("Host 已就绪（调试中）。命令在顶栏「检视」。"
                       "API：I3 α SetBPX；可用菜单「API 命中闸停」。"
                       "Path：薄映射 Lab Trace（D87；非 .trace64）。"));
    hostBanner_->setStyleSheet(
        QStringLiteral("QLabel { background: #d1e7dd; color: #0f5132; padding: 8px; border: 1px solid #badbcc; }"));
    pathBtn_->setText(QStringLiteral("Path 追踪（Lab Trace 薄）"));
    pathBtn_->setStyleSheet(QString());
    pathBtn_->setEnabled(true);
    pathBtn_->setToolTip(
        QStringLiteral("打开 Path 面板。开录→Lab Trace 文本落盘（有意差异，非 Novus .trace64）；"
                       "灌步请手动步过/继续。"));
    apiBtn_->setText(QStringLiteral("API 时间线（开录 · I3）"));
    apiBtn_->setStyleSheet(QString());
    apiBtn_->setEnabled(true);
    apiBtn_->setToolTip(QStringLiteral("默认探针已撤高频 user32；仅 MessageBoxW 等。"
                                       "配合「命中闸停」开关。"));
    apiHitStopChk_->setEnabled(true);
  } else {
    hostBanner_->setText(
        QStringLiteral("Host 未就绪：请先锚定并「进入调试」。仅锚定（Running）不算。"
                       "PE 概览可独立加载（顶栏「检视」），不依赖 Host。"));
    hostBanner_->setStyleSheet(
        QStringLiteral("QLabel { background: #fff3cd; color: #664d03; padding: 8px; border: 1px solid #ffecb5; }"));
    pathBtn_->setText(QStringLiteral("Path 追踪（未接通）"));
    pathBtn_->setStyleSheet(QStringLiteral("color: gray;"));
    pathBtn_->setEnabled(true);  // 可点出 §10.1 说明
    pathBtn_->setToolTip(
        QStringLiteral("路径追踪（W-02）本阶段在 NovusLab 未接 Trace 引擎。"
                       "请用 NovusDbg 插件「路径追踪(WindowCommon)」或命令 wcpath。"
                       "PE / API 时间线仍在本壳推进。"));
    apiBtn_->setText(QStringLiteral("API 时间线（未接通）"));
    apiBtn_->setStyleSheet(QStringLiteral("color: gray;"));
    apiBtn_->setEnabled(true);
    apiBtn_->setToolTip(QStringLiteral("未接通 · 见账本 W-03 · 待 I3（α SetBPX）"));
    apiHitStopChk_->setEnabled(false);
  }
  syncInspectMenuActions();
}

bool InspectModePage::apiHitStopEnabled() const {
  return apiHitStopChk_ && apiHitStopChk_->isChecked();
}

bool InspectModePage::loadPeFile(const QString& path, QString* errOut) {
  if (path.isEmpty()) {
    const QString msg = QStringLiteral("路径为空");
    if (errOut) *errOut = msg;
    status_->setText(QStringLiteral("W · PE 失败"));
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
    peView_->setPlainText(QStringLiteral("PE 解析失败\n%1\n%2\n").arg(path, msg));
    status_->setText(QStringLiteral("W · PE 失败"));
    return false;
  }

  char summary[1024];
  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) {
    const QString msg = QStringLiteral("format_summary 失败");
    if (errOut) *errOut = msg;
    status_->setText(QStringLiteral("W · PE 失败"));
    return false;
  }

  const QString body = QStringLiteral("%1\n%2").arg(path, QString::fromUtf8(summary));
  setPeText(body);
  status_->setText(QStringLiteral("W · PE 已加载"));
  if (errOut) errOut->clear();
  return true;
}

void InspectModePage::setPeText(const QString& text) {
  peView_->setPlainText(text);
}
