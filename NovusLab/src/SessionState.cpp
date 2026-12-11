#include "SessionState.h"

SessionState::SessionState(QObject* parent) : QObject(parent) {}

QString SessionState::phaseLabel() const {
  switch (phase_) {
    case SessionPhase::Detached:
      return QStringLiteral("未附加");
    case SessionPhase::Attaching:
      return QStringLiteral("附加中");
    case SessionPhase::Running:
      return QStringLiteral("运行");
    case SessionPhase::Paused:
      return QStringLiteral("暂停");
    case SessionPhase::Disconnected:
      return QStringLiteral("已断开");
  }
  return QStringLiteral("?");
}

QString SessionState::summaryLine() const {
  if (phase_ == SessionPhase::Detached) {
    return QStringLiteral("目标：未附加");
  }
  const QString pidPart =
      pid_ ? QStringLiteral("pid %1").arg(pid_) : QStringLiteral("pid —");
  const QString pathPart = path_.isEmpty() ? QStringLiteral("—") : path_;
  const QString archPart = arch_.isEmpty() ? QStringLiteral("—") : arch_;
  QString line = QStringLiteral("目标：%1 · %2 · %3 · %4")
                     .arg(pidPart, pathPart, archPart, phaseLabel());
  if (phase_ == SessionPhase::Disconnected && !lastFrameNote_.isEmpty()) {
    line += QStringLiteral(" · ") + lastFrameNote_;
  }
  return line;
}

void SessionState::beginAttachStub(const QString& displayName) {
  phase_ = SessionPhase::Attaching;
  path_ = displayName;
  emit taskStatus(QStringLiteral("附加中…"));
  emit logLine(QStringLiteral("附加请求（桩）：%1").arg(displayName));
  emit changed();

  // M0 桩：假装附加成功，真后端见 DebugBackendClient。
  phase_ = SessionPhase::Paused;
  pid_ = 1000;
  arch_ = QStringLiteral("x64");
  lastFrameNote_.clear();
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("附加成功（桩）pid=%1").arg(pid_));
  emit changed();
}

void SessionState::markAttachFailed(const QString& reason) {
  phase_ = SessionPhase::Detached;
  pid_ = 0;
  path_.clear();
  arch_.clear();
  emit problem(reason);
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("附加失败：%1").arg(reason));
  emit changed();
}

void SessionState::markDetachedPreserveFrame() {
  phase_ = SessionPhase::Disconnected;
  lastFrameNote_ = QStringLiteral("最后一帧只读");
  emit problem(QStringLiteral("目标已断开，可重新附加"));
  emit logLine(QStringLiteral("会话断开（保留最后一帧）"));
  emit changed();
}

void SessionState::resetToEmpty() {
  phase_ = SessionPhase::Detached;
  pid_ = 0;
  path_.clear();
  arch_.clear();
  lastFrameNote_.clear();
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("已回到未附加"));
  emit changed();
}
