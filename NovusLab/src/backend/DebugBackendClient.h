#pragma once

#include "platform/ProcessAnchor.h"

#include <QObject>

/**
 * D21 P1 调试后端客户端。
 * 现况（D33）：同进程进程锚定；对照 Novus AttachDebugger，待迁外进程（D28）。
 */
class DebugBackendClient : public QObject {
  Q_OBJECT
public:
  explicit DebugBackendClient(QObject* parent = nullptr);

  bool isConnected() const { return connected_; }
  bool hasAnchor() const { return anchored_; }
  ProcessAnchorInfo anchor() const { return anchor_; }

public slots:
  /** 锚定 pid；成功发 anchored，失败发 anchorFailed。 */
  void anchorProcess(quint32 pid);
  void clearAnchor();

signals:
  void connectedChanged(bool on);
  void anchored(const ProcessAnchorInfo& info);
  void anchorFailed(const QString& reason);
  void log(const QString& line);

private:
  bool connected_ = false;
  bool anchored_ = false;
  ProcessAnchorInfo anchor_;
};
