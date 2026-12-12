#include "backend/DebugBackendClient.h"

DebugBackendClient::DebugBackendClient(QObject* parent) : QObject(parent) {}

void DebugBackendClient::anchorProcess(quint32 pid) {
  emit log(QStringLiteral(
      "DebugBackend：进程锚定（同进程 WinAPI；对照 Titan AttachDebugger，未调用）pid=%1")
               .arg(pid));
  const auto r = ProcessAnchor::query(pid);
  if (!r.ok) {
    connected_ = false;
    anchored_ = false;
    anchor_ = {};
    emit connectedChanged(false);
    emit anchorFailed(r.error);
    return;
  }
  connected_ = true;
  anchored_ = true;
  anchor_ = r.info;
  emit connectedChanged(true);
  emit anchored(r.info);
}

void DebugBackendClient::clearAnchor() {
  connected_ = false;
  anchored_ = false;
  anchor_ = {};
  emit log(QStringLiteral("DebugBackend：已清除锚定"));
  emit connectedChanged(false);
}
