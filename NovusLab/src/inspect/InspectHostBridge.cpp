#include "inspect/InspectHostBridge.h"

#include "SessionState.h"
#include "backend/DebugBackendClient.h"

#include "TitanEngine.h"

#include <QDesktopServices>
#include <QFile>
#include <QString>
#include <QUrl>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>

#ifdef _MSC_VER
#  include <string.h>
#endif

InspectHostBridge* InspectHostBridge::s_active = nullptr;

InspectHostBridge::InspectHostBridge(QObject* parent) : QObject(parent) {
  fillOps();
}

void InspectHostBridge::bind(DebugBackendClient* client, SessionState* session) {
  client_ = client;
  session_ = session;
  fillOps();
  emitReadyChanged();
}

void InspectHostBridge::fillOps() {
  std::memset(&pathOps_, 0, sizeof(pathOps_));
  pathOps_.userdata = this;
  pathOps_.exec_direct = &InspectHostBridge::cbExecDirect;
  pathOps_.exec_async = &InspectHostBridge::cbExecAsync;
  pathOps_.is_debugging = &InspectHostBridge::cbIsDebugging;
  pathOps_.is_running = &InspectHostBridge::cbIsRunning;
  pathOps_.request_pause = &InspectHostBridge::cbRequestPause;
  pathOps_.log = &InspectHostBridge::cbLog;
  pathOps_.open_trace_file = &InspectHostBridge::cbOpenTraceFile;

  std::memset(&apiOps_, 0, sizeof(apiOps_));
  apiOps_.userdata = this;
  apiOps_.is_debugging = &InspectHostBridge::cbApiIsDebugging;
  apiOps_.set_api_bp = &InspectHostBridge::cbSetApiBp;
  apiOps_.set_api_bp_only_main = &InspectHostBridge::cbSetApiBpOnlyMain;
  apiOps_.clear_all_api_bps = &InspectHostBridge::cbClearAllApiBps;
  apiOps_.log = &InspectHostBridge::cbApiLog;
  apiOps_.resume = &InspectHostBridge::cbApiResume;
}

void InspectHostBridge::installPathHost() {
  if (!bound()) return;
  fillOps();
  wc_path_set_host(&pathOps_);
  installed_ = true;
  s_active = this;
  emitReadyChanged();
}

void InspectHostBridge::installApiHost() {
  if (!bound()) return;
  fillOps();
  wc_api_set_host(&apiOps_);
  installed_ = true;
  s_active = this;
  emitReadyChanged();
}

void InspectHostBridge::uninstall() {
  cbClearAllApiBps(this);
  wc_path_set_host(nullptr);
  wc_api_set_host(nullptr);
  installed_ = false;
  if (s_active == this) s_active = nullptr;
  emitReadyChanged();
}

bool InspectHostBridge::hostReady() const {
  return bound() && installed_ && session_ && session_->isDebugging();
}

void InspectHostBridge::emitReadyChanged() {
  emit hostReadyChanged(hostReady());
}

InspectHostBridge* InspectHostBridge::fromUser(void* userdata) {
  return static_cast<InspectHostBridge*>(userdata);
}

bool InspectHostBridge::isApiProbeArmed(std::uint64_t addr) const {
  if (!addr) return false;
  for (int i = 0; i < armedCount_; ++i) {
    if (armed_[i].active && armed_[i].addr == addr) return true;
  }
  return false;
}

void InspectHostBridge::setApiHitStopEnabled(bool stopOnHit) {
  apiHitStop_ = stopOnHit;
  if (client_) {
    emit client_->log(stopOnHit ? QStringLiteral("API 命中：停住")
                                : QStringLiteral("API 命中：只记日志，不停住"));
  }
}

void InspectHostBridge::armedClear() {
  std::memset(armed_, 0, sizeof(armed_));
  armedCount_ = 0;
}

void InspectHostBridge::armedAdd(std::uint64_t addr, const char* module, const char* api) {
  if (!addr || armedCount_ >= kMaxArmed) return;
  for (int i = 0; i < armedCount_; ++i) {
    if (armed_[i].addr == addr) {
      armed_[i].active = 1;
      return;
    }
  }
  ArmedBp& slot = armed_[armedCount_++];
  slot.addr = addr;
  slot.active = 1;
  std::snprintf(slot.name, sizeof(slot.name), "%s.%s", module ? module : "?", api ? api : "?");
}

void InspectHostBridge::armedDeactivate(std::uint64_t addr) {
  for (int i = 0; i < armedCount_; ++i) {
    if (armed_[i].addr == addr) armed_[i].active = 0;
  }
}

const char* InspectHostBridge::armedName(std::uint64_t addr) const {
  for (int i = 0; i < armedCount_; ++i) {
    if (armed_[i].active && armed_[i].addr == addr) return armed_[i].name;
  }
  return nullptr;
}

std::uint64_t InspectHostBridge::resolveRemoteProc(const char* module, const char* api) const {
  if (!module || !api || !api[0]) return 0;

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return 0;
  HANDLE hProcess = pi->hProcess;

  BOOL wow = FALSE;
  const bool targetWow64 = IsWow64Process(hProcess, &wow) && wow;

  HMODULE mods[1024];
  DWORD needed = 0;
  // Wow64 目标必须列 32 位模块；默认 Enum 常只见 64 位转接层，探针址会挂歪
  const bool enumerated =
      targetWow64
          ? (EnumProcessModulesEx(hProcess, mods, sizeof(mods), &needed, LIST_MODULES_32BIT) &&
             needed > 0)
          : (EnumProcessModules(hProcess, mods, sizeof(mods), &needed) && needed > 0);
  if (!enumerated) return 0;
  const int count = static_cast<int>(needed / sizeof(HMODULE));

  char want[MAX_PATH];
  std::snprintf(want, sizeof(want), "%s", module);
  // strip .dll if present for compare flexibility
  const size_t wantLen = std::strlen(want);

  HMODULE remoteBase = nullptr;
  char modPath[MAX_PATH];
  for (int i = 0; i < count; ++i) {
    if (!GetModuleBaseNameA(hProcess, mods[i], modPath, MAX_PATH)) continue;
    // basename match: kernel32 / kernel32.dll
    if (_strnicmp(modPath, want, wantLen) != 0) continue;
    const char next = modPath[wantLen];
    if (next == '\0' || _stricmp(modPath + wantLen, ".dll") == 0 ||
        _stricmp(modPath + wantLen, ".DLL") == 0) {
      remoteBase = mods[i];
      break;
    }
  }
  if (!remoteBase) return 0;

  // R1：本机同名模块 GetProcAddress 取 RVA，再加远程基址（系统 DLL 通用）
  // Wow64：必须从 SysWOW64 取 32 位导出，不能用本机 64 位 kernel32 的 RVA
  HMODULE localMod = nullptr;
  bool localLoaded = false;
  if (targetWow64) {
    char wowPath[MAX_PATH] = {};
    UINT n = GetSystemWow64DirectoryA(wowPath, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
      char full[MAX_PATH];
      std::snprintf(full, sizeof(full), "%s\\%s.dll", wowPath, module);
      localMod = LoadLibraryExA(full, nullptr, DONT_RESOLVE_DLL_REFERENCES);
      if (localMod) localLoaded = true;
    }
  }
  if (!localMod) {
    char localName[MAX_PATH];
    std::snprintf(localName, sizeof(localName), "%s.dll", module);
    localMod = GetModuleHandleA(localName);
    if (!localMod) {
      localMod = LoadLibraryA(localName);
      if (localMod) localLoaded = true;
    }
  }
  if (!localMod) {
    localMod = GetModuleHandleA(module);
  }
  if (!localMod) return 0;

  FARPROC localProc = GetProcAddress(localMod, api);
  std::uint64_t result = 0;
  if (localProc) {
    const auto rva =
        reinterpret_cast<std::uint64_t>(localProc) - reinterpret_cast<std::uint64_t>(localMod);
    result = reinterpret_cast<std::uint64_t>(remoteBase) + rva;
  }
  if (localLoaded) FreeLibrary(localMod);
  return result;
}

void InspectHostBridge::softBpThunk() {
  if (s_active) s_active->handleSoftBpOnWorker();
}

void InspectHostBridge::handleSoftBpOnWorker() {
  if (!client_ || !session_) return;

  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  HANDLE hProcess = pi ? pi->hProcess : nullptr;
  if (!hProcess) return;

  // SoftBP 在「事件线程」上：多线程读文件时 CreateProcess 主线程 CIP 对不上探针 → 静默丢命中
  DWORD eventTid = 0;
  const DEBUG_EVENT* dbgEv = GetDebugData();
  if (dbgEv) eventTid = dbgEv->dwThreadId;
  if (eventTid == 0 && pi && pi->hThread) eventTid = GetThreadId(pi->hThread);

  HANDLE hEventThread = eventTid ? OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION |
                                                  THREAD_SUSPEND_RESUME,
                                              FALSE, eventTid)
                                 : nullptr;
  const bool ownThread = hEventThread != nullptr;
  HANDLE hThread = hEventThread ? hEventThread : (pi ? pi->hThread : nullptr);
  if (!hThread) return;

  auto closeEventThread = [&]() {
    if (ownThread && hEventThread) CloseHandle(hEventThread);
  };

  std::uint64_t cip = static_cast<std::uint64_t>(GetContextDataEx(hThread, UE_CIP));
  const char* name = armedName(cip);
  // INT3 有时 CIP 已越过断点字节：用异常址兜底
  if (!name && dbgEv && dbgEv->dwDebugEventCode == EXCEPTION_DEBUG_EVENT) {
    const auto ea = reinterpret_cast<std::uint64_t>(
        dbgEv->u.Exception.ExceptionRecord.ExceptionAddress);
    if (ea && armedName(ea)) {
      cip = ea;
      name = armedName(cip);
    }
  }
  if (!name) {
    closeEventThread();
    return;
  }

  WC_ApiSnapshot as{};
  wc_api_snapshot(&as);
  if (as.phase != WC_API_RECORDING) {
    DeleteBPX(static_cast<ULONG_PTR>(cip));
    armedDeactivate(cip);
    closeEventThread();
    return;
  }

  std::uint64_t ret = 0;
  const int ptrBytes = client_->pointerBytes();
  const auto csp = GetContextDataEx(hThread, UE_CSP);
  if (csp) {
    ULONG_PTR tmp = 0;
    SIZE_T got = 0;
    const SIZE_T want = (ptrBytes == 4) ? 4 : sizeof(tmp);
    if (MemoryReadSafe(hProcess, reinterpret_cast<LPVOID>(csp), &tmp, want, &got) &&
        got == want) {
      ret = static_cast<std::uint64_t>(tmp);
      if (ptrBytes == 4) ret &= 0xffffffffull;
    }
  }

  char fromMod[MAX_PATH] = {};
  std::uint64_t retBase = 0;
  std::uint64_t mainBase = 0;
  HMODULE mods[1024];
  DWORD needed = 0;
  BOOL wow = FALSE;
  const bool targetWow64 = IsWow64Process(hProcess, &wow) && wow;
  const bool modsOk =
      targetWow64
          ? (EnumProcessModulesEx(hProcess, mods, sizeof(mods), &needed, LIST_MODULES_32BIT) &&
             needed >= sizeof(HMODULE))
          : (EnumProcessModules(hProcess, mods, sizeof(mods), &needed) &&
             needed >= sizeof(HMODULE));
  if (modsOk) {
    mainBase = reinterpret_cast<std::uint64_t>(mods[0]);
    if (ret) {
      const int count = static_cast<int>(needed / sizeof(HMODULE));
      for (int i = 0; i < count; ++i) {
        MODULEINFO mi{};
        if (!GetModuleInformation(hProcess, mods[i], &mi, sizeof(mi))) continue;
        const auto base = reinterpret_cast<std::uint64_t>(mi.lpBaseOfDll);
        const auto end = base + mi.SizeOfImage;
        if (ret >= base && ret < end) {
          retBase = base;
          GetModuleBaseNameA(hProcess, mods[i], fromMod, MAX_PATH);
          break;
        }
      }
    }
  }

  int fromMain = 1;
  if (ret) {
    if (mainBase)
      fromMain = (retBase == mainBase) ? 1 : 0;
    else
      fromMain = fromMod[0] ? 1 : 0;
  }

  // G-HND-FILEIO / FILEIO-DOCK：Create 解路径；Read/Write 句柄+长度+缓冲前缀
  char pathHint[WC_API_HINT_LEN] = {};
  std::uint64_t fileHandle = 0;
  std::uint32_t byteN = 0;
  unsigned char preview[WC_API_PREVIEW_LEN] = {};
  std::uint32_t previewN = 0;
  const QString apiName = QString::fromUtf8(name);
  const bool isCreateW = apiName.contains(QStringLiteral("CreateFileW"), Qt::CaseInsensitive);
  const bool isCreateA = apiName.contains(QStringLiteral("CreateFileA"), Qt::CaseInsensitive);
  const bool isDeleteW = apiName.contains(QStringLiteral("DeleteFileW"), Qt::CaseInsensitive);
  const bool isDeleteA = apiName.contains(QStringLiteral("DeleteFileA"), Qt::CaseInsensitive);
  const bool isRead = apiName.contains(QStringLiteral("ReadFile"), Qt::CaseInsensitive);
  const bool isWrite = apiName.contains(QStringLiteral("WriteFile"), Qt::CaseInsensitive);

  auto stackArg = [&](int index0) -> std::uint64_t {
    // x86 stdcall：[ESP+4*(1+i)]
    if (!csp || ptrBytes != 4) return 0;
    ULONG_PTR a = 0;
    SIZE_T got = 0;
    const ULONG_PTR off = static_cast<ULONG_PTR>(4 + index0 * 4);
    if (MemoryReadSafe(hProcess, reinterpret_cast<LPVOID>(csp + off), &a, 4, &got) && got == 4)
      return static_cast<std::uint64_t>(a) & 0xffffffffull;
    return 0;
  };
  auto firstArg = [&]() -> std::uint64_t {
    if (ptrBytes == 4) return stackArg(0);
    return static_cast<std::uint64_t>(GetContextDataEx(hThread, UE_RCX));
  };
  auto secondArg = [&]() -> std::uint64_t {
    if (ptrBytes == 4) return stackArg(1);
    return static_cast<std::uint64_t>(GetContextDataEx(hThread, UE_RDX));
  };
  auto thirdArg = [&]() -> std::uint64_t {
    if (ptrBytes == 4) return stackArg(2);
    return static_cast<std::uint64_t>(GetContextDataEx(hThread, UE_R8));
  };

  if (isCreateW || isDeleteW) {
    const std::uint64_t p = firstArg();
    if (p) {
      wchar_t wbuf[260] = {};
      SIZE_T got = 0;
      if (MemoryReadSafe(hProcess, reinterpret_cast<LPVOID>(p), wbuf, sizeof(wbuf) - sizeof(wchar_t),
                         &got) &&
          got >= sizeof(wchar_t)) {
        wbuf[(sizeof(wbuf) / sizeof(wchar_t)) - 1] = 0;
        const QByteArray utf8 = QString::fromWCharArray(wbuf).toUtf8();
        std::snprintf(pathHint, sizeof(pathHint), "%s", utf8.constData());
      }
    }
  } else if (isCreateA || isDeleteA) {
    const std::uint64_t p = firstArg();
    if (p) {
      char abuf[260] = {};
      SIZE_T got = 0;
      if (MemoryReadSafe(hProcess, reinterpret_cast<LPVOID>(p), abuf, sizeof(abuf) - 1, &got) &&
          got > 0) {
        abuf[sizeof(abuf) - 1] = 0;
        std::snprintf(pathHint, sizeof(pathHint), "%s", abuf);
      }
    }
  } else if (isRead || isWrite) {
    fileHandle = firstArg();
    const std::uint64_t bufPtr = secondArg();
    byteN = static_cast<std::uint32_t>(thirdArg() & 0xffffffffull);
    if (fileHandle)
      std::snprintf(pathHint, sizeof(pathHint), "h=0x%llX",
                    static_cast<unsigned long long>(fileHandle));
    // Write：入口缓冲已有内容；Read：入口缓冲可能未填（仍尽量采，便于跟进）
    if (bufPtr && byteN > 0) {
      const SIZE_T want = static_cast<SIZE_T>(
          (std::min)(byteN, static_cast<std::uint32_t>(WC_API_PREVIEW_LEN)));
      SIZE_T got = 0;
      if (MemoryReadSafe(hProcess, reinterpret_cast<LPVOID>(bufPtr), preview, want, &got) &&
          got > 0)
        previewN = static_cast<std::uint32_t>(got);
    }
  }

  const int accepted = wc_api_on_hit_detail(
      name, ret, fromMod, fromMain, pathHint[0] ? pathHint : nullptr, fileHandle, byteN,
      previewN > 0 ? preview : nullptr, previewN);
  if (accepted) {
    const bool fileMode = wc_api_is_file_io_mode() != 0;
    // 文件监控默认不停闸（host_log 已推事件）；完整 API 时间线仍跟 apiHitStop_
    if (apiHitStop_ && !fileMode) {
      client_->blockAtHitUntilGate();
    } else if (!fileMode) {
      emit apiEventLogged(QStringLiteral("I3 命中（不停闸）%1 ret=0x%2")
                              .arg(QString::fromUtf8(name))
                              .arg(ret, 0, 16));
    }
  }
  // 过滤跳过：回调返回后 Titan 继续跑；resume 回调刻意 no-op 防污染闸
  closeEventThread();
}

int InspectHostBridge::cbIsDebugging(void* userdata) {
  auto* self = fromUser(userdata);
  if (!self || !self->session_) return 0;
  return self->session_->isDebugging() ? 1 : 0;
}

int InspectHostBridge::cbIsRunning(void* userdata) {
  auto* self = fromUser(userdata);
  if (!self || !self->session_) return 0;
  return self->session_->phase() == SessionPhase::DebugRunning ? 1 : 0;
}

int InspectHostBridge::cbRequestPause(void* userdata) {
  auto* self = fromUser(userdata);
  if (!self || !self->client_ || !self->session_ || !self->session_->isDebugging()) return 0;
  self->client_->pauseDebug();
  return 1;
}

void InspectHostBridge::cbLog(void* userdata, const char* line) {
  auto* self = fromUser(userdata);
  if (!self || !line) return;
  const QString q = QString::fromUtf8(line);
  if (self->client_) emit self->client_->log(q);
  emit self->apiEventLogged(q);
}

int InspectHostBridge::cbExecDirect(void* userdata, const char* cmd) {
  auto* self = fromUser(userdata);
  if (!self || !self->client_ || !cmd) return 0;
  if (_stricmp(cmd, "run") == 0) {
    self->client_->continueDebug();
    return 1;
  }
  if (_stricmp(cmd, "pause") == 0) {
    self->client_->pauseDebug();
    return 1;
  }

  // D87 ★B：Path → Lab Trace 映射（有意差异：文本 CIP 落盘，非 Novus .trace64）
  if (_strnicmp(cmd, "TraceSetStepFilter", 18) == 0) {
    emit self->client_->log(
        QStringLiteral("Path/Lab：TraceSetStepFilter 接受（子集；过滤器未实现）· %1")
            .arg(QString::fromUtf8(cmd)));
    return 1;
  }
  if (_strnicmp(cmd, "StartTraceRecording", 19) == 0) {
    const char* p = cmd + 19;
    while (*p == ' ' || *p == '\t') ++p;
    std::string path;
    if (*p == '"') {
      ++p;
      while (*p && *p != '"') path.push_back(*p++);
    } else {
      while (*p && *p != ' ' && *p != '\t') path.push_back(*p++);
    }
    if (path.empty()) {
      emit self->client_->log(QStringLiteral("Path/Lab：StartTraceRecording 缺路径"));
      return 0;
    }
    self->pathTraceFile_ = QString::fromLocal8Bit(path.c_str());
    self->client_->clearTraceLog();
    self->client_->setTraceRecording(true);
    emit self->client_->log(
        QStringLiteral("Path/Lab：开录 → Lab Trace（文本落盘，非 .trace64）· %1")
            .arg(self->pathTraceFile_));
    return 1;
  }
  if (_stricmp(cmd, "StopTraceRecording") == 0) {
    self->client_->setTraceRecording(false);
    const QStringList rows = self->client_->traceLogRows();
    if (!self->pathTraceFile_.isEmpty()) {
      QFile f(self->pathTraceFile_);
      if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write("# NovusLab Path thin · Lab Trace text (NOT Novus .trace64 binary)\n");
        for (const QString& row : rows) {
          f.write(row.toUtf8());
          f.write("\n", 1);
        }
        f.close();
        emit self->client_->log(
            QStringLiteral("Path/Lab：已停并落盘 %1 行 → %2")
                .arg(rows.size())
                .arg(self->pathTraceFile_));
      } else {
        emit self->client_->log(
            QStringLiteral("Path/Lab：停录 OK，但写文件失败 · %1").arg(self->pathTraceFile_));
      }
    } else {
      emit self->client_->log(QStringLiteral("Path/Lab：停录（无开录路径）"));
    }
    return 1;
  }

  emit self->client_->log(
      QStringLiteral("HostOps exec_direct 未办：%1").arg(QString::fromUtf8(cmd)));
  return 0;
}

int InspectHostBridge::cbExecAsync(void* userdata, const char* cmd) {
  auto* self = fromUser(userdata);
  if (!self || !self->client_) return 0;
  if (!cmd) return 0;

  // D87/D95 ★B：ticnd [N] → Lab 闸自动 StepOver（有意差异，非 .trace64 / 引擎 ticnd）
  if (_strnicmp(cmd, "ticnd", 5) == 0) {
    int n = 1;
    const char* p = cmd + 5;
    while (*p == ' ' || *p == '\t') ++p;
    if (*p) {
      n = std::atoi(p);
      if (n < 1) n = 1;
      if (n > 32) n = 32;
    }
    emit self->client_->log(
        QStringLiteral("Path/Lab：ticnd %1（Lab 闸自动步过，≠ 引擎/.trace64）· %2")
            .arg(n)
            .arg(QString::fromUtf8(cmd)));
    if (self->client_->isAtEventGate()) {
      self->client_->setPathAutoSteps(n - 1);
      self->client_->stepOver();
    } else {
      self->client_->setPathAutoSteps(n);
      emit self->client_->log(
          QStringLiteral("Path/Lab：非闸上——已排队 %1 次自动步过（下次停住起灌）").arg(n));
    }
    return 1;
  }

  emit self->client_->log(QStringLiteral("HostOps exec_async 未办：%1").arg(QString::fromUtf8(cmd)));
  return 0;
}

void InspectHostBridge::cbOpenTraceFile(void* userdata, const char* path) {
  auto* self = fromUser(userdata);
  if (!path || path[0] == '\0') return;
  const QString p = QString::fromLocal8Bit(path);
  if (!QDesktopServices::openUrl(QUrl::fromLocalFile(p)) && self && self->client_) {
    emit self->client_->log(QStringLiteral("HostOps open_trace_file 失败：%1").arg(p));
  }
}

int InspectHostBridge::cbApiIsDebugging(void* userdata) {
  return cbIsDebugging(userdata);
}

int InspectHostBridge::cbSetApiBp(void* userdata, const char* module, const char* api, int enable) {
  auto* self = fromUser(userdata);
  if (!self || !self->client_) return 0;

  const std::uint64_t addr = self->resolveRemoteProc(module, api);
  if (!addr) {
    emit self->client_->log(QStringLiteral("I3 SetBPX 解析失败：%1.%2（模块未加载？）")
                                .arg(QString::fromUtf8(module ? module : "?"),
                                     QString::fromUtf8(api ? api : "?")));
    return 0;
  }

  if (enable) {
    if (!SetBPX(static_cast<ULONG_PTR>(addr), UE_BREAKPOINT, &InspectHostBridge::softBpThunk)) {
      emit self->client_->log(
          QStringLiteral("I3 SetBPX 失败 @ 0x%1").arg(addr, 0, 16));
      return 0;
    }
    self->armedAdd(addr, module, api);
    emit self->client_->log(QStringLiteral("I3 SetBPX OK %1.%2 @ 0x%3")
                                .arg(QString::fromUtf8(module), QString::fromUtf8(api))
                                .arg(addr, 0, 16));
    return 1;
  }

  DeleteBPX(static_cast<ULONG_PTR>(addr));
  self->armedDeactivate(addr);
  return 1;
}

int InspectHostBridge::cbSetApiBpOnlyMain(void* userdata, const char*, const char*) {
  (void)userdata;
  return 1;  // filtering in SoftBP / wc_api_on_hit
}

void InspectHostBridge::cbClearAllApiBps(void* userdata) {
  auto* self = fromUser(userdata);
  if (!self) return;
  for (int i = 0; i < self->armedCount_; ++i) {
    if (!self->armed_[i].addr) continue;
    DeleteBPX(static_cast<ULONG_PTR>(self->armed_[i].addr));
  }
  self->armedClear();
}

void InspectHostBridge::cbApiLog(void* userdata, const char* line) {
  cbLog(userdata, line);
}

int InspectHostBridge::cbApiResume(void* userdata) {
  // 过滤跳过时核会调 resume。SoftBP 返回后 Titan 自己续跑；此处勿 requestGate 防污染。
  (void)userdata;
  return 1;
}
