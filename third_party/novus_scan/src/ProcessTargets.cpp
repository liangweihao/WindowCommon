#include "novus_scan/ProcessTargets.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <tlhelp32.h>

#include <unordered_map>
#include <unordered_set>

namespace novus_scan {
namespace {

std::string wideToUtf8(const wchar_t* w)
{
  if(!w || !w[0])
    return {};
  const int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr);
  if(n <= 1)
    return {};
  std::string out(static_cast<size_t>(n - 1), '\0');
  WideCharToMultiByte(CP_UTF8, 0, w, -1, &out[0], n, nullptr, nullptr);
  return out;
}

}  // namespace

std::vector<ProcInfo> listProcesses()
{
  std::vector<ProcInfo> out;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if(snap == INVALID_HANDLE_VALUE)
    return out;
  PROCESSENTRY32W pe{};
  pe.dwSize = sizeof(pe);
  if(Process32FirstW(snap, &pe))
  {
    do
    {
      if(pe.th32ProcessID == 0)
        continue;
      ProcInfo info;
      info.pid = pe.th32ProcessID;
      info.ppid = pe.th32ParentProcessID;
      info.name = wideToUtf8(pe.szExeFile);
      out.push_back(std::move(info));
    } while(Process32NextW(snap, &pe));
  }
  CloseHandle(snap);
  return out;
}

ProcInfo findProcess(std::uint32_t pid)
{
  ProcInfo empty;
  empty.pid = pid;
  if(pid == 0)
    return empty;
  for(const auto& p : listProcesses())
  {
    if(p.pid == pid)
      return p;
  }
  return empty;
}

std::vector<ProcInfo> scanTargets(std::uint32_t rootPid, bool includeDescendants)
{
  std::vector<ProcInfo> out;
  if(rootPid == 0)
    return out;
  const auto all = listProcesses();
  std::unordered_map<std::uint32_t, ProcInfo> byPid;
  byPid.reserve(all.size());
  for(const auto& p : all)
    byPid[p.pid] = p;

  auto itRoot = byPid.find(rootPid);
  ProcInfo rootInfo;
  if(itRoot != byPid.end())
    rootInfo = itRoot->second;
  else
  {
    rootInfo.pid = rootPid;
    rootInfo.name = "pid=" + std::to_string(rootPid);
  }

  if(!includeDescendants)
  {
    out.push_back(rootInfo);
    return out;
  }

  std::unordered_set<std::uint32_t> selected;
  selected.insert(rootPid);
  bool changed = true;
  while(changed)
  {
    changed = false;
    for(const auto& p : all)
    {
      if(selected.count(p.ppid) && !selected.count(p.pid))
      {
        selected.insert(p.pid);
        changed = true;
      }
    }
  }

  out.push_back(rootInfo);
  for(const auto& p : all)
  {
    if(p.pid == rootPid)
      continue;
    if(selected.count(p.pid))
      out.push_back(p);
  }
  return out;
}

}  // namespace novus_scan
