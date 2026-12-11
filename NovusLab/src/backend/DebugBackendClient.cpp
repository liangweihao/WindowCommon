#include "backend/DebugBackendClient.h"

DebugBackendClient::DebugBackendClient(QObject* parent) : QObject(parent) {}

void DebugBackendClient::connectStub() {
  connected_ = true;
  emit log(QStringLiteral("DebugBackend：已连接桩（外进程协议待定）"));
  emit connectedChanged(true);
}

void DebugBackendClient::detachStub() {
  connected_ = false;
  emit log(QStringLiteral("DebugBackend：已断开桩"));
  emit connectedChanged(false);
}
