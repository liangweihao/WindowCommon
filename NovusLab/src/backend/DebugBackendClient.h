#pragma once

#include "platform/ProcessAnchor.h"

#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <condition_variable>
#include <mutex>

/**
 * D33 锚定 + D41/D50 Titan 调试（同进程工人线程过渡 · D40）。
 * Attach KillOnExit=false（D39）；detach≠stop。
 */
class DebugBackendClient : public QObject {
  Q_OBJECT
public:
  explicit DebugBackendClient(QObject* parent = nullptr);
  ~DebugBackendClient() override;

  bool isConnected() const { return connected_; }
  bool hasAnchor() const { return anchored_; }
  bool isDebugging() const { return debugging_.load(); }
  ProcessAnchorInfo anchor() const { return anchor_; }

public slots:
  void anchorProcess(quint32 pid);
  void clearAnchor();

  /** 已锚定后进入 Titan 调试。 */
  void enterDebug(quint32 pid);
  void continueDebug();
  /** D39：脱离，目标留活。 */
  void detachDebug();
  /** D39：停止调试，可杀目标。 */
  void stopDebug();

signals:
  void connectedChanged(bool on);
  void anchored(const ProcessAnchorInfo& info);
  void anchorFailed(const QString& reason);
  void debugStarted();
  void debugStopped(const QStringList& disasmLines, const QString& regsText);
  void debugContinued();
  void debugEnded(bool targetAlive);
  void debugFailed(const QString& reason);
  void log(const QString& line);

private:
  enum class GateAction { None, Continue, Detach, Stop };

  static void onAttachCallback();
  void handleAttachOnWorker();
  void requestGate(GateAction action);
  QStringList buildDisasm(quintptr hProcess, quint64 cip) const;
  QString buildRegs(quintptr hThread) const;

  bool connected_ = false;
  bool anchored_ = false;
  ProcessAnchorInfo anchor_;

  std::atomic<bool> debugging_{false};
  std::mutex gateMu_;
  std::condition_variable gateCv_;
  GateAction gateAction_ = GateAction::None;
  quint32 debugPid_ = 0;
};
