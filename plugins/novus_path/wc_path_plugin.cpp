/*
 * NovusDbg thin entry — WindowCommon Path Trace (B1) + CAP-A API timeline.
 */
#include "_plugins.h"

#include <stdio.h>
#include <string.h>

#include "WindowCommon/wc_api.h"
#include "WindowCommon/wc_path.h"

static int gPluginHandle = 0;
enum { MENU_OPEN_UI = 1 };

struct ArmedBp {
  duint addr;
  char name[WC_API_NAME_LEN];
  int active;
};

static ArmedBp gArmed[64];
static int gArmedCount = 0;

static int HostExecDirect(void *, const char *cmd) {
  return DbgCmdExecDirect(cmd) ? 1 : 0;
}

static int HostExecAsync(void *, const char *cmd) {
  return DbgCmdExec(cmd) ? 1 : 0;
}

static int HostIsDebugging(void *) { return DbgIsDebugging() ? 1 : 0; }

static int HostIsRunning(void *) { return DbgIsRunning() ? 1 : 0; }

static int HostRequestPause(void *) { return DbgCmdExecDirect("pause") ? 1 : 0; }

static void HostLog(void *, const char *line) {
  if (line) _plugin_logputs(line);
}

static void HostOpenTrace(void *, const char *path) {
  if (!path || !path[0]) return;
  char cmd[320];
  sprintf_s(cmd, "opentrace \"%s\"", path);
  if (!DbgCmdExecDirect(cmd))
    _plugin_logprintf("[wc_path] opentrace failed; path=%s\n", path);
}

static void OpenTraceFn(const char *path) { HostOpenTrace(nullptr, path); }

static void ArmedClear() {
  memset(gArmed, 0, sizeof(gArmed));
  gArmedCount = 0;
}

static void ArmedAdd(duint addr, const char *module, const char *api) {
  if (!addr || gArmedCount >= (int)(sizeof(gArmed) / sizeof(gArmed[0]))) return;
  for (int i = 0; i < gArmedCount; ++i) {
    if (gArmed[i].addr == addr) {
      gArmed[i].active = 1;
      return;
    }
  }
  ArmedBp *slot = &gArmed[gArmedCount++];
  slot->addr = addr;
  slot->active = 1;
  sprintf_s(slot->name, "%s.%s", module, api);
}

static const char *ArmedName(duint addr) {
  for (int i = 0; i < gArmedCount; ++i) {
    if (gArmed[i].active && gArmed[i].addr == addr) return gArmed[i].name;
  }
  return nullptr;
}

static int HostSetApiBp(void *, const char *module, const char *api, int enable) {
  if (!module || !api) return 0;
  char expr[128];
  sprintf_s(expr, "%s.%s", module, api);
  const duint addr = DbgValFromString(expr);
  if (!addr) {
    /* Module may not be loaded yet — soft fail. */
    return 0;
  }
  char cmd[192];
  if (enable) {
    sprintf_s(cmd, "bp 0x%llX", (unsigned long long)addr);
    if (!DbgCmdExecDirect(cmd)) return 0;
    ArmedAdd(addr, module, api);
    /* Silent only. Do NOT FastResume: it skips CB_BREAKPOINT when breakCondition==0. */
    sprintf_s(cmd, "SetBreakpointSilent 0x%llX, 1", (unsigned long long)addr);
    DbgCmdExecDirect(cmd);
    /* Clear any leftover condition so every hit enters the plugin callback. */
    sprintf_s(cmd, "bpcnd 0x%llX, \"1\"", (unsigned long long)addr);
    DbgCmdExecDirect(cmd);
    return 1;
  }
  sprintf_s(cmd, "bc 0x%llX", (unsigned long long)addr);
  DbgCmdExecDirect(cmd);
  for (int i = 0; i < gArmedCount; ++i) {
    if (gArmed[i].addr == addr) gArmed[i].active = 0;
  }
  return 1;
}

static int HostSetApiBpOnlyMain(void *, const char *, const char *) {
  /* Filtering is done in CbBreakpoint (soft only_from_app). */
  return 1;
}

static void HostClearAllApiBps(void *) {
  char cmd[96];
  for (int i = 0; i < gArmedCount; ++i) {
    if (!gArmed[i].addr) continue;
    sprintf_s(cmd, "bc 0x%llX", (unsigned long long)gArmed[i].addr);
    DbgCmdExecDirect(cmd);
  }
  ArmedClear();
}

static int HostResume(void *) {
  /* Only continue if still in API session (stop may have raced). */
  WC_ApiSnapshot as = {};
  wc_api_snapshot(&as);
  if (as.phase != WC_API_RECORDING) return 0;
  return DbgCmdExec("run") ? 1 : 0;
}

static void EnsureHosts() {
  WC_PathHostOps pops = {};
  pops.exec_direct = HostExecDirect;
  pops.exec_async = HostExecAsync;
  pops.is_debugging = HostIsDebugging;
  pops.is_running = HostIsRunning;
  pops.request_pause = HostRequestPause;
  pops.log = HostLog;
  pops.open_trace_file = HostOpenTrace;
  wc_path_set_host(&pops);
  wc_path_ui_set_open_trace_fn(OpenTraceFn);

  WC_ApiHostOps aops = {};
  aops.is_debugging = HostIsDebugging;
  aops.set_api_bp = HostSetApiBp;
  aops.set_api_bp_only_main = HostSetApiBpOnlyMain;
  aops.clear_all_api_bps = HostClearAllApiBps;
  aops.log = HostLog;
  aops.resume = HostResume;
  wc_api_set_host(&aops);
}

static void OpenUi() {
  EnsureHosts();
  wc_path_ui_show(nullptr);
  _plugin_logputs("[wc_path] 路径窗：指令 Trace 或「开API录」（CAP-A，可边跑）");
}

static bool CbWcPath(int argc, char **argv) {
  EnsureHosts();
  const char *sub = (argc >= 2 && argv[1]) ? argv[1] : "ui";
  if (!_stricmp(sub, "ui") || !_stricmp(sub, "show")) {
    OpenUi();
    return true;
  }
  if (!_stricmp(sub, "on") || !_stricmp(sub, "start")) {
    int steps = 3000;
    if (argc >= 3 && argv[2]) steps = atoi(argv[2]);
    const WC_PathStatus st = wc_path_start_and_go(steps);
    return st == WC_PATH_OK || st == WC_PATH_ERR_ALREADY;
  }
  if (!_stricmp(sub, "go")) {
    int steps = 3000;
    if (argc >= 3 && argv[2]) steps = atoi(argv[2]);
    return wc_path_go(steps) == WC_PATH_OK;
  }
  if (!_stricmp(sub, "off") || !_stricmp(sub, "stop")) {
    WC_PathSnapshot snap = {};
    WC_PathStatus st = wc_path_stop(&snap);
    return st == WC_PATH_OK || st == WC_PATH_ERR_EMPTY_TRACE;
  }
  if (!_stricmp(sub, "api") || !_stricmp(sub, "apion")) {
    const WC_ApiStatus st = wc_api_start();
    return st == WC_API_OK || st == WC_API_ERR_ALREADY;
  }
  if (!_stricmp(sub, "apioff")) {
    const WC_ApiStatus st = wc_api_stop();
    return st == WC_API_OK || st == WC_API_ERR_NOT_ACTIVE;
  }
  if (!_stricmp(sub, "status")) {
    WC_PathSnapshot snap = {};
    wc_path_snapshot(&snap);
    _plugin_logprintf("[wc_path] phase=%d go_batches=%d steps=%d bytes=%d\n", (int)snap.phase,
                      snap.go_batches, snap.go_steps_requested, snap.trace_bytes);
    WC_ApiSnapshot as = {};
    wc_api_snapshot(&as);
    _plugin_logprintf("[wc_api] phase=%d events=%d bp=%d/%d\n", (int)as.phase, as.event_count,
                      as.bp_ok, as.bp_fail);
    return true;
  }
  _plugin_logputs("[wc_path] usage: wcpath ui|on|go|off|api|apioff|status");
  return false;
}

static bool CbWcPathUi(int, char **) {
  OpenUi();
  return true;
}

static void CbBreakpoint(CBTYPE, void *callbackInfo) {
  auto *info = static_cast<PLUG_CB_BREAKPOINT *>(callbackInfo);
  if (!info || !info->breakpoint) return;
  const duint addr = info->breakpoint->addr;
  const char *name = ArmedName(addr);
  if (!name) return;

  EnsureHosts();
  WC_ApiSnapshot as = {};
  wc_api_snapshot(&as);
  if (as.phase != WC_API_RECORDING) {
    /* Stale probe after 停API — delete and do not keep pausing. */
    char cmd[96];
    sprintf_s(cmd, "bc 0x%llX", (unsigned long long)addr);
    DbgCmdExecDirect(cmd);
    DbgCmdExec("run");
    return;
  }

  uint64_t ret = 0;
  const duint sp = DbgValFromString("csp");
  if (sp) {
    duint tmp = 0;
    if (DbgMemRead(sp, &tmp, sizeof(tmp))) ret = (uint64_t)tmp;
  }
  char fromMod[MAX_MODULE_SIZE] = {};
  if (ret) DbgGetModuleAt((duint)ret, fromMod);

  int fromMain = 1;
  if (ret) {
    const duint mainBase = DbgValFromString("mod.main()");
    duint retBase = 0;
    if (DbgFunctions() && DbgFunctions()->ModBaseFromAddr)
      retBase = DbgFunctions()->ModBaseFromAddr((duint)ret);
    if (!retBase) {
      char expr[80];
      sprintf_s(expr, "mod.base(0x%llX)", (unsigned long long)ret);
      retBase = DbgValFromString(expr);
    }
    /* Accept main module; if mod.main() is 0, fall back to any non-empty module name. */
    if (mainBase)
      fromMain = (retBase == mainBase) ? 1 : 0;
    else
      fromMain = fromMod[0] ? 1 : 0;
  }

  /* V2 核侧接受命中不再自动 resume；插件保持旧 UX：收下后继续跑。 */
  if (wc_api_on_hit(name, ret, fromMod, fromMain))
    DbgCmdExec("run");
}

extern "C" __declspec(dllexport) bool pluginit(PLUG_INITSTRUCT *initStruct) {
  initStruct->pluginVersion = 2;
  initStruct->sdkVersion = PLUG_SDKVERSION;
  strncpy_s(initStruct->pluginName, "路径追踪(WindowCommon)", _TRUNCATE);
  gPluginHandle = initStruct->pluginHandle;
  _plugin_registercommand(gPluginHandle, "wcpath", CbWcPath, false);
  _plugin_registercommand(gPluginHandle, "wcpathui", CbWcPathUi, false);
  _plugin_registercallback(gPluginHandle, CB_BREAKPOINT, CbBreakpoint);
  EnsureHosts();
  ArmedClear();
  return true;
}

extern "C" __declspec(dllexport) bool plugstop() {
  EnsureHosts();
  wc_api_stop();
  ArmedClear();
  _plugin_unregistercommand(gPluginHandle, "wcpath");
  _plugin_unregistercommand(gPluginHandle, "wcpathui");
  wc_path_set_host(nullptr);
  wc_api_set_host(nullptr);
  return true;
}

extern "C" __declspec(dllexport) void plugsetup(PLUG_SETUPSTRUCT *setupStruct) {
  _plugin_menuaddentry(setupStruct->hMenu, MENU_OPEN_UI, "打开路径追踪窗");
  _plugin_logputs("[WindowCommon Path] v2：指令 Trace + CAP-A「开API录」；命令 wcpathui");
}

extern "C" __declspec(dllexport) void CBMENUENTRY(CBTYPE, PLUG_CB_MENUENTRY *info) {
  if (info->hEntry == MENU_OPEN_UI) OpenUi();
}
