#include "backend/DebugBackendClient.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <Windows.h>
#include <iphlpapi.h>

#include <vector>

namespace {
QString tcpStateName(DWORD state) {
  switch (state) {
    case MIB_TCP_STATE_CLOSED:
      return QStringLiteral("CLOSED");
    case MIB_TCP_STATE_LISTEN:
      return QStringLiteral("LISTEN");
    case MIB_TCP_STATE_SYN_SENT:
      return QStringLiteral("SYN_SENT");
    case MIB_TCP_STATE_SYN_RCVD:
      return QStringLiteral("SYN_RCVD");
    case MIB_TCP_STATE_ESTAB:
      return QStringLiteral("ESTAB");
    case MIB_TCP_STATE_FIN_WAIT1:
      return QStringLiteral("FIN_WAIT1");
    case MIB_TCP_STATE_FIN_WAIT2:
      return QStringLiteral("FIN_WAIT2");
    case MIB_TCP_STATE_CLOSE_WAIT:
      return QStringLiteral("CLOSE_WAIT");
    case MIB_TCP_STATE_CLOSING:
      return QStringLiteral("CLOSING");
    case MIB_TCP_STATE_LAST_ACK:
      return QStringLiteral("LAST_ACK");
    case MIB_TCP_STATE_TIME_WAIT:
      return QStringLiteral("TIME_WAIT");
    case MIB_TCP_STATE_DELETE_TCB:
      return QStringLiteral("DELETE_TCB");
    default:
      return QStringLiteral("state=%1").arg(state);
  }
}

QString ipv4Dot(DWORD addrNbo) {
  const quint32 lip = ntohl(addrNbo);
  return QStringLiteral("%1.%2.%3.%4")
      .arg((lip >> 24) & 255)
      .arg((lip >> 16) & 255)
      .arg((lip >> 8) & 255)
      .arg(lip & 255);
}
}  // namespace

bool DebugBackendClient::buildTcpRowsForDebugPid(QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load() || debugPid_ == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  DWORD size = 0;
  const DWORD probe = GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET,
                                          TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
  if (size == 0 && probe != ERROR_INSUFFICIENT_BUFFER) {
    if (errorOut) {
      if (probe == ERROR_ACCESS_DENIED)
        *errorOut = QStringLiteral("TCP 枚举权限不足（ACCESS_DENIED）");
      else
        *errorOut = QStringLiteral("TCP 表空/失败 err=%1").arg(probe);
    }
    return false;
  }
  std::vector<char> buf(size ? size : 16);
  auto* table = reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buf.data());
  const DWORD st =
      GetExtendedTcpTable(table, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
  if (st != NO_ERROR) {
    if (errorOut) {
      if (st == ERROR_ACCESS_DENIED)
        *errorOut = QStringLiteral("GetExtendedTcpTable 权限不足（ACCESS_DENIED）");
      else
        *errorOut = QStringLiteral("GetExtendedTcpTable 失败 err=%1").arg(st);
    }
    return false;
  }
  QStringList body;
  int n = 0;
  for (DWORD i = 0; i < table->dwNumEntries && n < 400; ++i) {
    const auto& r = table->table[i];
    if (r.dwOwningPid != debugPid_) continue;
    // R-253：本地/远端/状态/PID
    body.append(QStringLiteral("%1:%2 → %3:%4  %5  pid=%6")
                    .arg(ipv4Dot(r.dwLocalAddr))
                    .arg(ntohs(static_cast<u_short>(r.dwLocalPort)))
                    .arg(ipv4Dot(r.dwRemoteAddr))
                    .arg(ntohs(static_cast<u_short>(r.dwRemotePort)))
                    .arg(tcpStateName(r.dwState))
                    .arg(r.dwOwningPid));
    ++n;
  }
  if (!rows) return n > 0;
  rows->append(QStringLiteral("pid=%1  tcp=%2  (IPv4 OWNER_PID)").arg(debugPid_).arg(n));
  if (body.isEmpty()) {
    rows->append(QStringLiteral("（本 PID 0 条 TCP 连接）"));
    return true;  // 诚实空表仍算成功，面板可显示
  }
  *rows += body;
  return true;
}
