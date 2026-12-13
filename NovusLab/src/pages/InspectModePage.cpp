#include "pages/InspectModePage.h"

#include <WindowCommon/wc_pe.h>

#include <QCheckBox>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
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

  auto* top = new QHBoxLayout();
  auto* loadBtn = new QPushButton(QStringLiteral("加载 PE 概览"), this);
  top->addWidget(loadBtn);
  pathBtn_ = new QPushButton(this);
  apiBtn_ = new QPushButton(this);
  top->addWidget(pathBtn_);
  top->addWidget(apiBtn_);
  apiHitStopChk_ = new QCheckBox(QStringLiteral("API 命中闸停"), this);
  apiHitStopChk_->setChecked(true);
  apiHitStopChk_->setToolTip(
      QStringLiteral("勾选=命中停住点继续（V2）；取消=只记日志不停闸（D65 ★B，减假卡死）"));
  connect(apiHitStopChk_, &QCheckBox::toggled, this, &InspectModePage::apiHitStopChanged);
  top->addWidget(apiHitStopChk_);
  top->addStretch(1);
  root->addLayout(top);

  peView_ = new QPlainTextEdit(this);
  peView_->setReadOnly(true);
  peView_->setPlainText(
      QStringLiteral("检视 W · PE 概览（W-01）\n选择可执行文件或 DLL 加载概览。\n"));
  root->addWidget(peView_, 1);

  status_ = new QLabel(QStringLiteral("W · 检视"), this);
  root->addWidget(status_);

  connect(loadBtn, &QPushButton::clicked, this, &InspectModePage::loadPeRequested);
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

  refreshHostChrome();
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
        QStringLiteral("Host 已就绪（调试中）。API：I3 α SetBPX；"
                       "可用「API 命中闸停」切换停/只记日志。"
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
                       "PE 概览可独立加载，不依赖 Host。"));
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
