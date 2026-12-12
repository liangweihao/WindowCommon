#pragma once

#include <QString>
#include <QVector>
#include <QtGlobal>

/** D33/35A：进程锚定查询（WinAPI）。对照 Novus AttachDebugger，本层不调用 Titan。 */
struct ProcessAnchorInfo {
  quint32 pid = 0;
  QString name;   // exe 名（Toolhelp）
  QString path;   // 完整路径（可能空=拒权）
  QString arch;   // x64 / x86 / —
  QString pathNote; // 可选：拒绝访问等
};

struct ProcessAnchorResult {
  bool ok = false;
  ProcessAnchorInfo info;
  QString error;
};

namespace ProcessAnchor {
QVector<ProcessAnchorInfo> listProcesses();
ProcessAnchorResult query(quint32 pid);
}
