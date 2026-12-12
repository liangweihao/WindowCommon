#pragma once

#include <QObject>
#include <QString>

/** 全局会话条状态（D16–D18 / 线框）。 */
enum class SessionPhase {
  Detached,
  Attaching,
  Running,
  Paused,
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

public slots:
  /** D33：开始锚定（UI 选进程中）。 */
  void beginAnchoring();
  /** D33/35A：锚定成功 → Running（非调试 Paused）。 */
  void completeAnchor(quint32 pid, const QString& path, const QString& arch);
  /** 36A：仅记录待 InitDebugW 的路径，不进入 Running。 */
  void setPendingDebugPath(const QString& path);
  void markAttachFailed(const QString& reason);
  void markDetachedPreserveFrame();
  void resetToEmpty();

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
