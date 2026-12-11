#pragma once

#include <QObject>

/** 20B · P1：外进程调试后端客户端（当前为桩）。 */
class DebugBackendClient : public QObject {
  Q_OBJECT
public:
  explicit DebugBackendClient(QObject* parent = nullptr);

  bool isConnected() const { return connected_; }

public slots:
  void connectStub();
  void detachStub();

signals:
  void connectedChanged(bool on);
  void log(const QString& line);

private:
  bool connected_ = false;
};
