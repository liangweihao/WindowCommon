#include "WindowCommon/wc_api.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

extern "C" {

static WC_ApiHostOps gHost = {};
static int gHaveHost = 0;
static WC_ApiPhase gPhase = WC_API_IDLE;
static char gHint[WC_API_HINT_LEN] = {};
static int gBpOk = 0;
static int gBpFail = 0;
static int gHitRaw = 0;
static int gHitSkipped = 0;
static uint32_t gSeq = 0;
static int gTotalEvents = 0;
static WC_ApiEvent gRing[WC_API_MAX_EVENTS];
static int gRingCount = 0;
static int gRingHead = 0; /* next write index */

static const WC_ApiProbe kDefaultProbes[] = {
    {"kernel32", "CreateFileW"},
    {"kernel32", "CreateFileA"},
    {"kernel32", "ReadFile"},
    {"kernel32", "WriteFile"},
    {"kernel32", "LoadLibraryW"},
    {"kernel32", "LoadLibraryExW"},
    {"kernel32", "GetProcAddress"},
    {"kernel32", "CreateProcessW"},
    {"kernel32", "VirtualAlloc"},
    {"kernel32", "VirtualProtect"},
    {"kernelbase", "CreateFileW"},
    {"kernelbase", "LoadLibraryExW"},
    {"advapi32", "RegOpenKeyExW"},
    {"advapi32", "RegSetValueExW"},
    {"advapi32", "RegQueryValueExW"},
    {"ws2_32", "connect"},
    {"ws2_32", "send"},
    {"ws2_32", "recv"},
    {"ws2_32", "WSAConnect"},
    /* user32 高频 UI API 已撤：点目标窗会连击 SoftBP+V2 闸，表现为「卡死」。
     * 需要窗口类探针时另开白名单磨合，勿塞回默认表。 */
    {"user32", "MessageBoxW"},
};

static const WC_ApiProbe kFileIoProbes[] = {
    {"kernel32", "CreateFileW"},
    {"kernel32", "CreateFileA"},
    {"kernel32", "ReadFile"},
    {"kernel32", "WriteFile"},
    {"kernel32", "DeleteFileW"},
    {"kernel32", "DeleteFileA"},
    {"kernelbase", "CreateFileW"},
    {"kernelbase", "CreateFileA"},
    {"kernelbase", "ReadFile"},
    {"kernelbase", "WriteFile"},
};

static int gFileIoMode = 0;
static int gAcceptAllModules = 0;

static void set_hint(const char *s) {
  if (!s) s = "";
  strncpy(gHint, s, sizeof(gHint) - 1);
  gHint[sizeof(gHint) - 1] = 0;
}

static void host_log(const char *line) {
  if (gHaveHost && gHost.log) gHost.log(gHost.userdata, line);
}

const char *wc_api_status_string(WC_ApiStatus st) {
  switch (st) {
    case WC_API_OK: return "ok";
    case WC_API_ERR_NULL: return "null";
    case WC_API_ERR_NO_HOST: return "no host";
    case WC_API_ERR_NOT_DEBUGGING: return "not debugging";
    case WC_API_ERR_ALREADY: return "already recording";
    case WC_API_ERR_NOT_ACTIVE: return "not active";
    case WC_API_ERR_HOST: return "host failed";
    default: return "unknown";
  }
}

void wc_api_set_host(const WC_ApiHostOps *ops) {
  if (!ops) {
    memset(&gHost, 0, sizeof(gHost));
    gHaveHost = 0;
    return;
  }
  gHost = *ops;
  gHaveHost = 1;
}

const WC_ApiProbe *wc_api_default_probes(int *count_out) {
  if (count_out) *count_out = (int)(sizeof(kDefaultProbes) / sizeof(kDefaultProbes[0]));
  return kDefaultProbes;
}

const WC_ApiProbe *wc_api_file_io_probes(int *count_out) {
  if (count_out) *count_out = (int)(sizeof(kFileIoProbes) / sizeof(kFileIoProbes[0]));
  return kFileIoProbes;
}

int wc_api_is_file_io_mode(void) { return gFileIoMode ? 1 : 0; }

void wc_api_clear_events(void) {
  gRingCount = 0;
  gRingHead = 0;
  gTotalEvents = 0;
  gSeq = 0;
}

static WC_ApiStatus start_with_probes(const WC_ApiProbe *probes, int n, int fileIo) {
  if (!gHaveHost || !gHost.set_api_bp) {
    set_hint("未注入宿主桥");
    return WC_API_ERR_NO_HOST;
  }
  if (!gHost.is_debugging || !gHost.is_debugging(gHost.userdata)) {
    set_hint("请先附加/打开目标");
    host_log("[wc_api] 【问题】未在调试中。");
    return WC_API_ERR_NOT_DEBUGGING;
  }
  if (gPhase == WC_API_RECORDING) {
    set_hint("已在录 API；先停再开");
    return WC_API_ERR_ALREADY;
  }

  wc_api_clear_events();
  gBpOk = 0;
  gBpFail = 0;
  gHitRaw = 0;
  gHitSkipped = 0;
  gFileIoMode = fileIo ? 1 : 0;
  gAcceptAllModules = fileIo ? 1 : 0;

  for (int i = 0; i < n; ++i) {
    if (!gHost.set_api_bp(gHost.userdata, probes[i].module, probes[i].api, 1)) {
      gBpFail++;
      continue;
    }
    gBpOk++;
  }

  if (gBpOk <= 0) {
    gFileIoMode = 0;
    gAcceptAllModules = 0;
    set_hint("一个 API 断点都没挂上（模块未加载？先 run 一会再开）");
    host_log("[wc_api] 【问题】白名单 BP 全失败。");
    return WC_API_ERR_HOST;
  }

  gPhase = WC_API_RECORDING;
  char hint[WC_API_HINT_LEN];
  if (fileIo) {
    sprintf_s(hint,
              "文件读写监控已开：探针 %d（失败 %d）。默认不停闸；.dll/.exe 装载不入环（给配置留位）。",
              gBpOk, gBpFail);
    host_log("[wc_api] 文件读写监控开录（全模块）");
  } else {
    sprintf_s(hint,
              "API 流水已开：探针 %d（失败 %d）。去点界面；停后看列表。"
              "过滤=主模块调用（插件内判断）。",
              gBpOk, gBpFail);
    host_log("[wc_api] CAP-A 开录（软 only_from_app）");
  }
  set_hint(hint);
  host_log(hint);
  return WC_API_OK;
}

void wc_api_snapshot(WC_ApiSnapshot *out) {
  if (!out) return;
  memset(out, 0, sizeof(*out));
  out->phase = gPhase;
  out->event_count = gTotalEvents;
  out->ring_count = gRingCount;
  out->bp_ok = gBpOk;
  out->bp_fail = gBpFail;
  out->hit_raw = gHitRaw;
  out->hit_skipped = gHitSkipped;
  strncpy(out->last_hint, gHint, sizeof(out->last_hint) - 1);
}

WC_ApiStatus wc_api_start(void) {
  int n = 0;
  const WC_ApiProbe *probes = wc_api_default_probes(&n);
  return start_with_probes(probes, n, 0);
}

WC_ApiStatus wc_api_start_file_io(void) {
  int n = 0;
  const WC_ApiProbe *probes = wc_api_file_io_probes(&n);
  return start_with_probes(probes, n, 1);
}

WC_ApiStatus wc_api_stop(void) {
  if (!gHaveHost) return WC_API_ERR_NO_HOST;

  /* Idle first so any late CB_BREAKPOINT will not resume/log. */
  const int was = (gPhase == WC_API_RECORDING);
  gPhase = WC_API_IDLE;
  const int wasFile = gFileIoMode;
  gFileIoMode = 0;
  gAcceptAllModules = 0;

  if (gHost.clear_all_api_bps)
    gHost.clear_all_api_bps(gHost.userdata);
  else if (gHost.set_api_bp) {
    int n = 0;
    const WC_ApiProbe *probes =
        wasFile ? wc_api_file_io_probes(&n) : wc_api_default_probes(&n);
    for (int i = 0; i < n; ++i)
      gHost.set_api_bp(gHost.userdata, probes[i].module, probes[i].api, 0);
  }

  if (!was) {
    set_hint("API 已空闲（已再清一次探针）");
    return WC_API_OK;
  }
  char hint[WC_API_HINT_LEN];
  if (gTotalEvents <= 0) {
    sprintf_s(hint,
              "已停，列表为空。原始命中 %d / 过滤掉 %d / 探针 %d。"
              "若原始=0：断点没进回调；若过滤≈原始：调用不自主模块。",
              gHitRaw, gHitSkipped, gBpOk);
  } else {
    sprintf_s(hint, "已停。捕获 %d 条（环内 %d；原始命中 %d，过滤 %d）。", gTotalEvents,
              gRingCount, gHitRaw, gHitSkipped);
  }
  set_hint(hint);
  host_log(hint);
  return WC_API_OK;
}

/** 文件监控：装载 DLL/EXE 等会刷爆环，默认不当「配置读写」入环。 */
static int path_looks_like_module_file(const char *path) {
  if (!path || !path[0]) return 0;
  const char *base = path;
  for (const char *p = path; *p; ++p) {
    if (*p == '\\' || *p == '/') base = p + 1;
  }
  const char *dot = strrchr(base, '.');
  if (dot && dot[1]) {
    if (_stricmp(dot, ".dll") == 0 || _stricmp(dot, ".exe") == 0 || _stricmp(dot, ".sys") == 0 ||
        _stricmp(dot, ".mui") == 0 || _stricmp(dot, ".cpl") == 0 || _stricmp(dot, ".ocx") == 0 ||
        _stricmp(dot, ".drv") == 0 || _stricmp(dot, ".efi") == 0 || _stricmp(dot, ".ax") == 0 ||
        _stricmp(dot, ".tsp") == 0)
      return 1;
  }
  /* WinSxS / 程序集旁路：几乎全是模块（路径大小写不敏感） */
  for (const char *p = path; *p; ++p) {
    if ((_strnicmp(p, "\\WinSxS\\", 8) == 0) || (_strnicmp(p, "/WinSxS/", 8) == 0) ||
        (_strnicmp(p, "\\Assembly\\", 10) == 0) || (_strnicmp(p, "\\assembly\\", 10) == 0))
      return 1;
  }
  return 0;
}

int wc_api_on_hit_detail(const char *api_name, uint64_t ret_addr, const char *from_mod,
                         int from_is_main, const char *path, uint64_t handle, uint32_t byte_n,
                         const unsigned char *preview, uint32_t preview_n) {
  if (gPhase != WC_API_RECORDING) return 0;
  gHitRaw++;
  if (!gAcceptAllModules && !from_is_main) {
    gHitSkipped++;
    if (gHaveHost && gHost.resume) gHost.resume(gHost.userdata);
    return 0;
  }
  /* 文件模式：带路径的 DLL/EXE Create 不入环，给配置/数据文件留位子 */
  if (gFileIoMode && path && path_looks_like_module_file(path)) {
    gHitSkipped++;
    return 0;
  }
  if (!api_name || !api_name[0]) api_name = "?";
  if (!from_mod) from_mod = "";

  WC_ApiEvent ev = {};
  ev.seq = ++gSeq;
#ifdef _WIN32
  ev.tick_ms = GetTickCount();
#else
  ev.tick_ms = 0;
#endif
  ev.ret_addr = ret_addr;
  strncpy(ev.api, api_name, sizeof(ev.api) - 1);
  strncpy(ev.from_mod, from_mod, sizeof(ev.from_mod) - 1);
  if (path && path[0]) strncpy(ev.path, path, sizeof(ev.path) - 1);
  ev.handle = handle;
  ev.byte_n = byte_n;
  if (preview && preview_n > 0) {
    if (preview_n > WC_API_PREVIEW_LEN) preview_n = WC_API_PREVIEW_LEN;
    memcpy(ev.preview, preview, preview_n);
    ev.preview_n = preview_n;
  }

  gRing[gRingHead] = ev;
  gRingHead = (gRingHead + 1) % WC_API_MAX_EVENTS;
  if (gRingCount < WC_API_MAX_EVENTS) gRingCount++;
  gTotalEvents++;

  char line[384];
  wc_api_format_event_line(&ev, line, (int)sizeof(line));
  host_log(line);

  /* V2 / I3：接受命中后不自动 resume——由宿主决定停住或续跑。
   * 过滤跳过仍走上方 resume。插件若要自动跑，在 on_hit 成功后自行 run。 */
  return 1;
}

int wc_api_on_hit_ex(const char *api_name, uint64_t ret_addr, const char *from_mod,
                     int from_is_main, const char *path) {
  return wc_api_on_hit_detail(api_name, ret_addr, from_mod, from_is_main, path, 0, 0, nullptr, 0);
}

int wc_api_on_hit(const char *api_name, uint64_t ret_addr, const char *from_mod,
                  int from_is_main) {
  return wc_api_on_hit_ex(api_name, ret_addr, from_mod, from_is_main, nullptr);
}

int wc_api_event_at(int index, WC_ApiEvent *out) {
  if (!out || index < 0 || index >= gRingCount) return 0;
  int oldest = (gRingCount < WC_API_MAX_EVENTS) ? 0 : gRingHead;
  int slot = (oldest + index) % WC_API_MAX_EVENTS;
  *out = gRing[slot];
  return 1;
}

int wc_api_format_event_line(const WC_ApiEvent *ev, char *buf, int bufc) {
  if (!ev || !buf || bufc < 8) return 0;
  char npart[48] = {};
  if (ev->byte_n)
    sprintf_s(npart, "  n=%u", ev->byte_n);
  else if (ev->preview_n)
    sprintf_s(npart, "  prev=%u", ev->preview_n);
  if (ev->path[0]) {
    if (ev->ret_addr)
      return sprintf_s(buf, (size_t)bufc, "#%u  %s  %s%s  ret=%llX  from=%s", ev->seq, ev->api,
                       ev->path, npart, (unsigned long long)ev->ret_addr,
                       ev->from_mod[0] ? ev->from_mod : "?");
    return sprintf_s(buf, (size_t)bufc, "#%u  %s  %s%s  from=%s", ev->seq, ev->api, ev->path,
                     npart, ev->from_mod[0] ? ev->from_mod : "?");
  }
  if (ev->handle) {
    if (ev->ret_addr)
      return sprintf_s(buf, (size_t)bufc, "#%u  %s  h=0x%llX%s  ret=%llX  from=%s", ev->seq,
                       ev->api, (unsigned long long)ev->handle, npart,
                       (unsigned long long)ev->ret_addr, ev->from_mod[0] ? ev->from_mod : "?");
    return sprintf_s(buf, (size_t)bufc, "#%u  %s  h=0x%llX%s  from=%s", ev->seq, ev->api,
                     (unsigned long long)ev->handle, npart,
                     ev->from_mod[0] ? ev->from_mod : "?");
  }
  if (ev->ret_addr)
    return sprintf_s(buf, (size_t)bufc, "#%u  %s%s  ret=%llX  from=%s", ev->seq, ev->api, npart,
                     (unsigned long long)ev->ret_addr,
                     ev->from_mod[0] ? ev->from_mod : "?");
  return sprintf_s(buf, (size_t)bufc, "#%u  %s%s  from=%s", ev->seq, ev->api, npart,
                   ev->from_mod[0] ? ev->from_mod : "?");
}

} /* extern "C" */
