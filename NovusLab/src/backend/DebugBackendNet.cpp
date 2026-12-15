#include "backend/DebugBackendClient.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <Windows.h>
#include <iphlpapi.h>

#include <cstring>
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

QString ipv6Bracket(const IN6_ADDR& a) {
  char buf[INET6_ADDRSTRLEN] = {};
  if (!InetNtopA(AF_INET6, &a, buf, sizeof(buf))) return QStringLiteral("?");
  return QStringLiteral("[%1]").arg(QString::fromLatin1(buf));
}
}  // namespace

bool DebugBackendClient::buildTcpRowsForDebugPid(QStringList* rows, QString* errorOut) const {
  if (rows) rows->clear();
  if (!debugging_.load() || debugPid_ == 0) {
    if (errorOut) *errorOut = QStringLiteral("未调试");
    return false;
  }

  QStringList body;
  int n4 = 0;
  int n6 = 0;
  int nu4 = 0;
  int nu6 = 0;
  QString lastErr;

  // IPv4 TCP
  {
    DWORD size = 0;
    const DWORD probe = GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET,
                                            TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
    if (size == 0 && probe != ERROR_INSUFFICIENT_BUFFER) {
      if (probe == ERROR_ACCESS_DENIED)
        lastErr = QStringLiteral("TCP 枚举权限不足（ACCESS_DENIED）");
      else if (probe != NO_ERROR)
        lastErr = QStringLiteral("TCP v4 表空/失败 err=%1").arg(probe);
    } else {
      std::vector<char> buf(size ? size : 16);
      auto* table = reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(buf.data());
      const DWORD st =
          GetExtendedTcpTable(table, &size, FALSE, AF_INET, TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
      if (st == NO_ERROR) {
        for (DWORD i = 0; i < table->dwNumEntries && n4 < 400; ++i) {
          const auto& r = table->table[i];
          if (r.dwOwningPid != debugPid_) continue;
          body.append(QStringLiteral("[v4] %1:%2 → %3:%4  %5  pid=%6")
                          .arg(ipv4Dot(r.dwLocalAddr))
                          .arg(ntohs(static_cast<u_short>(r.dwLocalPort)))
                          .arg(ipv4Dot(r.dwRemoteAddr))
                          .arg(ntohs(static_cast<u_short>(r.dwRemotePort)))
                          .arg(tcpStateName(r.dwState))
                          .arg(r.dwOwningPid));
          ++n4;
        }
      } else if (st == ERROR_ACCESS_DENIED) {
        lastErr = QStringLiteral("GetExtendedTcpTable 权限不足（ACCESS_DENIED）");
      } else {
        lastErr = QStringLiteral("GetExtendedTcpTable v4 失败 err=%1").arg(st);
      }
    }
  }

  // IPv6 TCP
  {
    DWORD size = 0;
    const DWORD probe = GetExtendedTcpTable(nullptr, &size, FALSE, AF_INET6,
                                            TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
    if (size != 0 || probe == ERROR_INSUFFICIENT_BUFFER) {
      std::vector<char> buf(size ? size : 16);
      auto* table = reinterpret_cast<MIB_TCP6TABLE_OWNER_PID*>(buf.data());
      const DWORD st =
          GetExtendedTcpTable(table, &size, FALSE, AF_INET6, TCP_TABLE_OWNER_PID_CONNECTIONS, 0);
      if (st == NO_ERROR) {
        for (DWORD i = 0; i < table->dwNumEntries && n6 < 400; ++i) {
          const auto& r = table->table[i];
          if (r.dwOwningPid != debugPid_) continue;
          IN6_ADDR loc{};
          IN6_ADDR rem{};
          memcpy(&loc, r.ucLocalAddr, sizeof(loc));
          memcpy(&rem, r.ucRemoteAddr, sizeof(rem));
          body.append(QStringLiteral("[v6] %1:%2 → %3:%4  %5  pid=%6")
                          .arg(ipv6Bracket(loc))
                          .arg(ntohs(static_cast<u_short>(r.dwLocalPort)))
                          .arg(ipv6Bracket(rem))
                          .arg(ntohs(static_cast<u_short>(r.dwRemotePort)))
                          .arg(tcpStateName(r.dwState))
                          .arg(r.dwOwningPid));
          ++n6;
        }
      } else if (st == ERROR_ACCESS_DENIED && lastErr.isEmpty()) {
        lastErr = QStringLiteral("GetExtendedTcpTable(v6) 权限不足（ACCESS_DENIED）");
      } else if (st != NO_ERROR && lastErr.isEmpty()) {
        lastErr = QStringLiteral("GetExtendedTcpTable v6 失败 err=%1").arg(st);
      }
    }
  }

  // R-941～948：本 PID UDP v4/v6（同面板）
  {
    DWORD size = 0;
    const DWORD probe =
        GetExtendedUdpTable(nullptr, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
    if (size != 0 || probe == ERROR_INSUFFICIENT_BUFFER) {
      std::vector<char> buf(size ? size : 16);
      auto* table = reinterpret_cast<MIB_UDPTABLE_OWNER_PID*>(buf.data());
      const DWORD st =
          GetExtendedUdpTable(table, &size, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
      if (st == NO_ERROR) {
        for (DWORD i = 0; i < table->dwNumEntries && nu4 < 400; ++i) {
          const auto& r = table->table[i];
          if (r.dwOwningPid != debugPid_) continue;
          body.append(QStringLiteral("[udp-v4] %1:%2  pid=%3")
                          .arg(ipv4Dot(r.dwLocalAddr))
                          .arg(ntohs(static_cast<u_short>(r.dwLocalPort)))
                          .arg(r.dwOwningPid));
          ++nu4;
        }
      } else if (st == ERROR_ACCESS_DENIED && lastErr.isEmpty()) {
        lastErr = QStringLiteral("GetExtendedUdpTable 权限不足（ACCESS_DENIED）");
      } else if (st != NO_ERROR && lastErr.isEmpty()) {
        lastErr = QStringLiteral("GetExtendedUdpTable v4 失败 err=%1").arg(st);
      }
    }
  }

  {
    DWORD size = 0;
    const DWORD probe =
        GetExtendedUdpTable(nullptr, &size, FALSE, AF_INET6, UDP_TABLE_OWNER_PID, 0);
    if (size != 0 || probe == ERROR_INSUFFICIENT_BUFFER) {
      std::vector<char> buf(size ? size : 16);
      auto* table = reinterpret_cast<MIB_UDP6TABLE_OWNER_PID*>(buf.data());
      const DWORD st =
          GetExtendedUdpTable(table, &size, FALSE, AF_INET6, UDP_TABLE_OWNER_PID, 0);
      if (st == NO_ERROR) {
        for (DWORD i = 0; i < table->dwNumEntries && nu6 < 400; ++i) {
          const auto& r = table->table[i];
          if (r.dwOwningPid != debugPid_) continue;
          IN6_ADDR loc{};
          memcpy(&loc, r.ucLocalAddr, sizeof(loc));
          body.append(QStringLiteral("[udp-v6] %1:%2  pid=%3")
                          .arg(ipv6Bracket(loc))
                          .arg(ntohs(static_cast<u_short>(r.dwLocalPort)))
                          .arg(r.dwOwningPid));
          ++nu6;
        }
      } else if (st == ERROR_ACCESS_DENIED && lastErr.isEmpty()) {
        lastErr = QStringLiteral("GetExtendedUdpTable(v6) 权限不足（ACCESS_DENIED）");
      } else if (st != NO_ERROR && lastErr.isEmpty()) {
        lastErr = QStringLiteral("GetExtendedUdpTable v6 失败 err=%1").arg(st);
      }
    }
  }

  const int nTcp = n4 + n6;
  const int nUdp = nu4 + nu6;
  if (nTcp == 0 && nUdp == 0 && !lastErr.isEmpty()) {
    if (errorOut) *errorOut = lastErr;
    return false;
  }
  if (!rows) return (nTcp + nUdp) > 0;
  rows->append(QStringLiteral("pid=%1  tcp=%2 (v4=%3 v6=%4)  udp=%5 (v4=%6 v6=%7)")
                   .arg(debugPid_)
                   .arg(nTcp)
                   .arg(n4)
                   .arg(n6)
                   .arg(nUdp)
                   .arg(nu4)
                   .arg(nu6));
  if (body.isEmpty()) {
    rows->append(QStringLiteral("（本 PID 0 条 TCP/UDP）"));
    return true;
  }
  *rows += body;
  return true;
}
