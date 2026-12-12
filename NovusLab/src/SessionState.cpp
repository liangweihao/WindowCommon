#include "SessionState.h"

SessionState::SessionState(QObject* parent) : QObject(parent) {}

bool SessionState::isAnchoredOrDebugging() const {
  return phase_ == SessionPhase::Running || phase_ == SessionPhase::DebugRunning ||
         phase_ == SessionPhase::Paused || phase_ == SessionPhase::Attaching;
}

bool SessionState::isDebugging() const {
  return phase_ == SessionPhase::DebugRunning || phase_ == SessionPhase::Paused;
}

QString SessionState::phaseLabel() const {
  switch (phase_) {
    case SessionPhase::Detached:
      return QStringLiteral("未附加");
    case SessionPhase::Attaching:
      return QStringLiteral("附加中");
    case SessionPhase::Running:
      return QStringLiteral("运行（已锚定）");
    case SessionPhase::DebugRunning:
      return QStringLiteral("调试运行");
    case SessionPhase::Paused:
      return QStringLiteral("调试暂停");
    case SessionPhase::Disconnected:
      return QStringLiteral("已断开");
  }
  return QStringLiteral("?");
}

QString SessionState::summaryLine() const {
  if (phase_ == SessionPhase::Detached) {
    QString line = QStringLiteral("目标：未附加");
    if (!pendingDebugPath_.isEmpty()) {
      line += QStringLiteral(" · 待调试文件：%1").arg(pendingDebugPath_);
    }
    return line;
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

void SessionState::beginAnchoring() {
  phase_ = SessionPhase::Attaching;
  emit taskStatus(QStringLiteral("附加中…"));
  emit logLine(QStringLiteral("进程锚定：选择目标…"));
  emit changed();
}

void SessionState::completeAnchor(quint32 pid, const QString& path, const QString& arch) {
  phase_ = SessionPhase::Running;
  pid_ = pid;
  path_ = path;
  arch_ = arch;
  lastFrameNote_.clear();
  pendingDebugPath_.clear();
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("进程锚定（非 Titan 调试会话）pid=%1 arch=%2 path=%3")
                   .arg(pid)
                   .arg(arch, path));
  emit problem(QStringLiteral("—"));
  emit changed();
}

void SessionState::setPendingDebugPath(const QString& path) {
  pendingDebugPath_ = path;
  emit logLine(
      QStringLiteral("已记录待调试路径（未调用 InitDebugW，非调试会话）：%1").arg(path));
  emit problem(QStringLiteral("打开文件调试尚未接通（对照 Novus InitDebugW）；当前仅记录路径"));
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
  pendingDebugPath_.clear();
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("已回到未附加"));
  emit changed();
}

void SessionState::markDebugRunning() {
  phase_ = SessionPhase::DebugRunning;
  emit taskStatus(QStringLiteral("调试进行中"));
  emit logLine(QStringLiteral("进入 Titan 调试会话（DebugRunning）"));
  emit problem(QStringLiteral("—"));
  emit changed();
}

void SessionState::markDebugPaused() {
  phase_ = SessionPhase::Paused;
  emit taskStatus(QStringLiteral("调试暂停"));
  emit logLine(QStringLiteral("调试停住（Paused）"));
  emit changed();
}

void SessionState::markDebugEndedKeepAnchor() {
  phase_ = SessionPhase::Running;
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("已脱离调试（目标留活 · 仍锚定）"));
  emit problem(QStringLiteral("—"));
  emit changed();
}

void SessionState::markDebugEndedDisconnected() {
  phase_ = SessionPhase::Disconnected;
  lastFrameNote_ = QStringLiteral("最后一帧只读");
  emit taskStatus(QStringLiteral("无后台任务"));
  emit logLine(QStringLiteral("调试已停止（目标可能已结束）"));
  emit problem(QStringLiteral("调试结束，可重新附加"));
  emit changed();
}
