#include "backend/DebugBackendClient.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <Windows.h>
#include <iphlpapi.h>

#include <vector>

bool DebugBackendClient::buildTcpRowsForDebugPid(QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load() || debugPid_ == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }
  DWORD size = 0;
  GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
  if (size == 0) {
    if (errorOut) *errorOut = QStringLiteral("TCP 表空/失败");
    return false;
  }
  std::vector<char> buf(size);
  auto* table = reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buf.data());
  if (GetExtendedTcpTable(table, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_CONNECTIONS, 0) !=
      NO_ERROR) {
    if (errorOut) *errorOut = QStringLiteral("GetExtendedTcpTable 失败");
    return false;
  }
  int n = 0;
  for (DWORD i = 0; i < table->dwNumEntries && n < 400; ++i) {
    const auto& r = table->table[i];
    if (r.dwOwningPid != debugPid_) continue;
    const quint32 lip = ntohl(r.dwLocalAddr);
    const quint32 rip = ntohl(r.dwRemoteAddr);
    rows->append(QStringLiteral("%1.%2.%3.%4:%5 → %6.%7.%8.%9:%10  state=%11")
                     .arg((lip >> 24) & 255)
                     .arg((lip >> 16) & 255)
                     .arg((lip >> 8) & 255)
                     .arg(lip & 255)
                     .arg(ntohs(static_cast<u_short>(r.dwLocalPort)))
                     .arg((rip >> 24) & 255)
                     .arg((rip >> 16) & 255)
                     .arg((rip >> 8) & 255)
                     .arg(rip & 255)
                     .arg(ntohs(static_cast<u_short>(r.dwRemotePort)))
                     .arg(r.dwState));
    ++n;
  }
  if (rows->isEmpty()) {
    if (errorOut) *errorOut = QStringLiteral("本 PID 无 TCP 连接行");
    return false;
  }
  return true;
}
