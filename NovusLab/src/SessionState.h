#pragma once

#include <QObject>
#include <QString>

/** 全局会话条状态（D16–D18 / D41 DebugRunning）。 */
enum class SessionPhase {
  Detached,
  Attaching,
  Running,        // 已锚定，非调试
  DebugRunning,   // Titan 调试在跑（D41）
  Paused,         // 调试停住
  Disconnected,
};

class SessionState : public QObject {
  Q_OBJECT
public:
  explicit SessionState(QObject* parent = nullptr);

  SessionPhase phase() const { return phase_; }
  quint32 pid() const { return pid_; }
  QString path() const { return path_; }
  QString arch() const { return arch_; }
  QString pendingDebugPath() const { return pendingDebugPath_; }

  QString phaseLabel() const;
  QString summaryLine() const;

  bool isAnchoredOrDebugging() const;
  bool isDebugging() const;

public slots:
  void beginAnchoring();
  void completeAnchor(quint32 pid, const QString& path, const QString& arch);
  void setPendingDebugPath(const QString& path);
  void markAttachFailed(const QString& reason);
  void markDetachedPreserveFrame();
  void resetToEmpty();

  /** D41：进入调试会话（工人 attach 已开始）。 */
  void markDebugRunning();
  /** D41：调试停住。 */
  void markDebugPaused();
  /** D41：调试结束回到锚定态（目标仍活）或断开。 */
  void markDebugEndedKeepAnchor();
  void markDebugEndedDisconnected();

signals:
  void changed();
  void problem(const QString& text);
  void taskStatus(const QString& text);
  void logLine(const QString& text);

private:
  SessionPhase phase_ = SessionPhase::Detached;
  quint32 pid_ = 0;
  QString path_;
  QString arch_;
  QString lastFrameNote_;
  QString pendingDebugPath_;
};
