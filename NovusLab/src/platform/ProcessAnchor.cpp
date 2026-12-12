#include "platform/ProcessAnchor.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <TlHelp32.h>

#include <QFileInfo>

namespace {

QString archOfProcess(HANDLE hProcess) {
  BOOL wow64 = FALSE;
  using IsWow64Process2Fn = BOOL(WINAPI*)(HANDLE, USHORT*, USHORT*);
  static auto pIsWow64Process2 = reinterpret_cast<IsWow64Process2Fn>(
      GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2"));
  if (pIsWow64Process2) {
    USHORT processMachine = 0;
    USHORT nativeMachine = 0;
    if (pIsWow64Process2(hProcess, &processMachine, &nativeMachine)) {
      if (processMachine == IMAGE_FILE_MACHINE_UNKNOWN) {
        // 非 WOW64：与本机同架构
#ifdef _WIN64
        return QStringLiteral("x64");
#else
        return QStringLiteral("x86");
#endif
      }
      if (processMachine == IMAGE_FILE_MACHINE_I386) return QStringLiteral("x86");
      if (processMachine == IMAGE_FILE_MACHINE_AMD64) return QStringLiteral("x64");
      if (processMachine == IMAGE_FILE_MACHINE_ARM64) return QStringLiteral("arm64");
      return QStringLiteral("other");
    }
  }
  if (IsWow64Process(hProcess, &wow64)) {
#ifdef _WIN64
    return wow64 ? QStringLiteral("x86") : QStringLiteral("x64");
#else
    return QStringLiteral("x86");
#endif
  }
  return QStringLiteral("—");
}

QString imagePathOf(HANDLE hProcess) {
  wchar_t buf[MAX_PATH * 4];
  DWORD size = static_cast<DWORD>(sizeof(buf) / sizeof(buf[0]));
  if (QueryFullProcessImageNameW(hProcess, 0, buf, &size)) {
    return QString::fromWCharArray(buf, static_cast<int>(size));
  }
  return {};
}

ProcessAnchorInfo fillFromPid(DWORD pid, const QString& nameFromSnap) {
  ProcessAnchorInfo info;
  info.pid = pid;
  info.name = nameFromSnap;
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (!h) {
    info.pathNote = QStringLiteral("拒绝访问");
    info.arch = QStringLiteral("—");
    return info;
  }
  info.path = imagePathOf(h);
  if (info.path.isEmpty()) {
    info.pathNote = QStringLiteral("路径不可读");
  } else if (info.name.isEmpty()) {
    info.name = QFileInfo(info.path).fileName();
  }
  info.arch = archOfProcess(h);
  CloseHandle(h);
  return info;
}

}  // namespace

QVector<ProcessAnchorInfo> ProcessAnchor::listProcesses() {
  QVector<ProcessAnchorInfo> out;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE) return out;

  PROCESSENTRY32W pe{};
  pe.dwSize = sizeof(pe);
  if (Process32FirstW(snap, &pe)) {
    do {
      if (pe.th32ProcessID == 0) continue;
      const QString name = QString::fromWCharArray(pe.szExeFile);
      out.push_back(fillFromPid(pe.th32ProcessID, name));
    } while (Process32NextW(snap, &pe));
  }
  CloseHandle(snap);
  return out;
}

ProcessAnchorResult ProcessAnchor::query(quint32 pid) {
  ProcessAnchorResult r;
  if (pid == 0) {
    r.error = QStringLiteral("无效 pid");
    return r;
  }
  // 确认进程仍在快照中（或至少能 Open）
  auto list = listProcesses();
  for (const auto& row : list) {
    if (row.pid == pid) {
      r.ok = true;
      r.info = row;
      return r;
    }
  }
  // 快照竞态：再直接 query
  HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
  if (!h) {
    r.error = QStringLiteral("无法打开进程 pid=%1（可能已退出或无权限）").arg(pid);
    return r;
  }
  CloseHandle(h);
  r.ok = true;
  r.info = fillFromPid(pid, {});
  return r;
}
