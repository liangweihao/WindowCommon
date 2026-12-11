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
    {"user32", "CreateWindowExW"},
    {"user32", "MessageBoxW"},
    {"user32", "SetWindowTextW"},
    {"user32", "SendMessageW"},
    {"user32", "ShowWindow"},
    {"user32", "UpdateWindow"},
    {"user32", "GetCursorPos"},
    {"user32", "ClientToScreen"},
    {"user32", "InvalidateRect"},
    {"user32", "SetWindowPos"},
};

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

void wc_api_clear_events(void) {
  gRingCount = 0;
  gRingHead = 0;
  gTotalEvents = 0;
  gSeq = 0;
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

  int n = 0;
  const WC_ApiProbe *probes = wc_api_default_probes(&n);
  for (int i = 0; i < n; ++i) {
    if (!gHost.set_api_bp(gHost.userdata, probes[i].module, probes[i].api, 1)) {
      gBpFail++;
      continue;
    }
    /* Do NOT set bpcnd here — wrong expr + FastResume skips plugin CB → 0 events. */
    gBpOk++;
  }

  if (gBpOk <= 0) {
    set_hint("一个 API 断点都没挂上（模块未加载？先 run 一会再开）");
    host_log("[wc_api] 【问题】白名单 BP 全失败。");
    return WC_API_ERR_HOST;
  }

  gPhase = WC_API_RECORDING;
  char hint[WC_API_HINT_LEN];
  sprintf_s(hint,
            "API 流水已开：探针 %d（失败 %d）。去点界面；停后看列表。"
            "过滤=主模块调用（插件内判断）。",
            gBpOk, gBpFail);
  set_hint(hint);
  host_log("[wc_api] CAP-A 开录（软 only_from_app）");
  host_log(hint);
  return WC_API_OK;
}

WC_ApiStatus wc_api_stop(void) {
  if (!gHaveHost) return WC_API_ERR_NO_HOST;

  /* Idle first so any late CB_BREAKPOINT will not resume/log. */
  const int was = (gPhase == WC_API_RECORDING);
  gPhase = WC_API_IDLE;

  if (gHost.clear_all_api_bps)
    gHost.clear_all_api_bps(gHost.userdata);
  else if (gHost.set_api_bp) {
    int n = 0;
    const WC_ApiProbe *probes = wc_api_default_probes(&n);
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

int wc_api_on_hit(const char *api_name, uint64_t ret_addr, const char *from_mod,
                  int from_is_main) {
  if (gPhase != WC_API_RECORDING) return 0;
  gHitRaw++;
  if (!from_is_main) {
    gHitSkipped++;
    if (gHaveHost && gHost.resume) gHost.resume(gHost.userdata);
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

  gRing[gRingHead] = ev;
  gRingHead = (gRingHead + 1) % WC_API_MAX_EVENTS;
  if (gRingCount < WC_API_MAX_EVENTS) gRingCount++;
  gTotalEvents++;

  char line[192];
  wc_api_format_event_line(&ev, line, (int)sizeof(line));
  host_log(line);

  if (gPhase == WC_API_RECORDING && gHaveHost && gHost.resume)
    gHost.resume(gHost.userdata);
  return 1;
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
  if (ev->ret_addr)
    return sprintf_s(buf, (size_t)bufc, "#%u  %s  ret=%llX  from=%s", ev->seq, ev->api,
                     (unsigned long long)ev->ret_addr,
                     ev->from_mod[0] ? ev->from_mod : "?");
  return sprintf_s(buf, (size_t)bufc, "#%u  %s  from=%s", ev->seq, ev->api,
                   ev->from_mod[0] ? ev->from_mod : "?");
}

} /* extern "C" */
