#include "WindowCommon/wc_path.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

extern "C" {

static WC_PathHostOps gHost = {};
static int gHaveHost = 0;
static WC_PathPhase gPhase = WC_PATH_IDLE;
static int gGoSteps = 0;
static int gGoBatches = 0;
static char gTracePath[260] = {};
static char gLastHint[256] = {};

static void set_hint(const char *s) {
  if (!s) s = "";
  strncpy(gLastHint, s, sizeof(gLastHint) - 1);
  gLastHint[sizeof(gLastHint) - 1] = 0;
}

static void host_log(const char *line) {
  if (gHaveHost && gHost.log) gHost.log(gHost.userdata, line);
}

static int host_direct(const char *cmd) {
  if (!gHaveHost || !gHost.exec_direct) return 0;
  return gHost.exec_direct(gHost.userdata, cmd) ? 1 : 0;
}

static int host_async(const char *cmd) {
  if (!gHaveHost || !gHost.exec_async) return 0;
  return gHost.exec_async(gHost.userdata, cmd) ? 1 : 0;
}

static int host_debugging() {
  if (!gHaveHost || !gHost.is_debugging) return 0;
  return gHost.is_debugging(gHost.userdata) ? 1 : 0;
}

static int host_running() {
  if (!gHaveHost || !gHost.is_running) return 0;
  return gHost.is_running(gHost.userdata) ? 1 : 0;
}

static int host_ensure_paused() {
  if (!host_running()) return 1;
  if (gHost.request_pause) {
    gHost.request_pause(gHost.userdata);
    /* brief spin: pause is async in host */
#ifdef _WIN32
    for (int i = 0; i < 50 && host_running(); ++i) Sleep(20);
#endif
  }
  if (host_running()) {
    set_hint("目标还在跑：请先暂停（F12），再灌步。跑着点灌步无效。");
    host_log("[wc_path] 【问题】调试目标在运行，ticnd 无法开跟踪。");
    host_log("[wc_path] 【你该怎么做】暂停 → 再点「灌步」或「开录并灌」");
    return 0;
  }
  return 1;
}

static int file_size_bytes(const char *path) {
#ifdef _WIN32
  WIN32_FILE_ATTRIBUTE_DATA fad;
  if (!path || !path[0]) return -1;
  if (!GetFileAttributesExA(path, GetFileExInfoStandard, &fad)) return -1;
  if (fad.nFileSizeHigh) return 0x7FFFFFFF;
  return (int)fad.nFileSizeLow;
#else
  (void)path;
  return -1;
#endif
}

const char *wc_path_status_string(WC_PathStatus st) {
  switch (st) {
    case WC_PATH_OK: return "ok";
    case WC_PATH_ERR_NULL: return "null";
    case WC_PATH_ERR_NO_HOST: return "no host ops";
    case WC_PATH_ERR_NOT_DEBUGGING: return "not debugging";
    case WC_PATH_ERR_ALREADY: return "already recording";
    case WC_PATH_ERR_NOT_ACTIVE: return "no active session";
    case WC_PATH_ERR_HOST_CMD: return "host command failed";
    case WC_PATH_ERR_EMPTY_TRACE: return "trace empty (no pathgo)";
    default: return "unknown";
  }
}

void wc_path_set_host(const WC_PathHostOps *ops) {
  if (!ops) {
    memset(&gHost, 0, sizeof(gHost));
    gHaveHost = 0;
    return;
  }
  gHost = *ops;
  gHaveHost = 1;
}

void wc_path_snapshot(WC_PathSnapshot *out) {
  if (!out) return;
  memset(out, 0, sizeof(*out));
  out->phase = gPhase;
  out->go_steps_requested = gGoSteps;
  out->go_batches = gGoBatches;
  strncpy(out->trace_path, gTracePath, sizeof(out->trace_path) - 1);
  out->trace_bytes = file_size_bytes(gTracePath);
  strncpy(out->last_hint, gLastHint, sizeof(out->last_hint) - 1);
}

WC_PathStatus wc_path_start(void) {
  if (!gHaveHost) {
    set_hint("未注入宿主桥（插件未入库）");
    return WC_PATH_ERR_NO_HOST;
  }
  if (!host_debugging()) {
    set_hint("请先附加/打开目标并停在一条指令上");
    host_log("[wc_path] 【问题】未在调试中。");
    host_log("[wc_path] 【你该怎么做】附加目标 → 停稳 → 再开录");
    return WC_PATH_ERR_NOT_DEBUGGING;
  }
  if (gPhase == WC_PATH_RECORDING) {
    set_hint("已在录制；要重开请先「停」");
    return WC_PATH_ERR_ALREADY;
  }

  gGoSteps = 0;
  gGoBatches = 0;
  gTracePath[0] = 0;

#ifdef _WIN32
  char tempDir[MAX_PATH] = {};
  if (!GetTempPathA(MAX_PATH, tempDir)) strcpy_s(tempDir, ".\\");
# ifdef _WIN64
  const char *traceExt = "trace64";
# else
  const char *traceExt = "trace32";
# endif
  sprintf_s(gTracePath, "%swc_path_%u_%lu.%s", tempDir,
            (unsigned)GetCurrentProcessId(), (unsigned long)GetTickCount(), traceExt);
#else
  snprintf(gTracePath, sizeof(gTracePath), "wc_path.trace32");
#endif

  /* StartTraceRecording only creates the file; pathgo/ticnd fills it. */
  if (!host_direct("TraceSetStepFilter user")) {
    set_hint("TraceSetStepFilter 失败");
    return WC_PATH_ERR_HOST_CMD;
  }
  char cmd[320];
  sprintf_s(cmd, "StartTraceRecording \"%s\"", gTracePath);
  if (!host_direct(cmd)) {
    set_hint("StartTraceRecording 失败");
    host_log("[wc_path] 【问题】Run Trace 没开成。");
    gTracePath[0] = 0;
    return WC_PATH_ERR_HOST_CMD;
  }

  gPhase = WC_PATH_RECORDING;
# ifdef _WIN64
  set_hint("已开录：下一步必须「灌步」，只开录会得到空 .trace64");
# else
  set_hint("已开录：下一步必须「灌步」，只开录会得到空 .trace32");
# endif
  host_log("[wc_path] Run Trace 已开录");
  host_log(gTracePath);
  host_log("[wc_path] 【你该怎么做】点「灌步」或 wcpath go 3000，再「停」");
  return WC_PATH_OK;
}

WC_PathStatus wc_path_go(int max_steps) {
  if (!gHaveHost) return WC_PATH_ERR_NO_HOST;
  if (!host_debugging()) return WC_PATH_ERR_NOT_DEBUGGING;
  if (gPhase != WC_PATH_RECORDING) {
    set_hint("还没开录；先「开录并灌」");
    host_log("[wc_path] 【问题】无活动会话。");
    host_log("[wc_path] 【你该怎么做】先「开录并灌」，不要只开录");
    return WC_PATH_ERR_NOT_ACTIVE;
  }
  if (max_steps < 1) max_steps = 1;
  if (max_steps > 200000) max_steps = 200000;

  if (!host_ensure_paused()) return WC_PATH_ERR_HOST_CMD;

  host_direct("TraceSetStepFilter user");
  char cmd[96];
  sprintf_s(cmd, "ticnd 0, %d", max_steps);
  /* Prefer async so UI does not freeze for 3000 steps; failure-to-queue is rare. */
  if (!host_async(cmd)) {
    set_hint("ticnd 排队失败（目标是否已在跟踪？）");
    host_log("[wc_path] 【问题】ticnd 没排上队。");
    return WC_PATH_ERR_HOST_CMD;
  }
  gGoSteps += max_steps;
  gGoBatches += 1;
  char hint[256];
  sprintf_s(hint, "正在灌步 %d（累计约 %d）。等停住后再「停」或再灌。", max_steps, gGoSteps);
  set_hint(hint);
  host_log(hint);
  return WC_PATH_OK;
}

WC_PathStatus wc_path_start_and_go(int go_steps) {
  if (go_steps <= 0) go_steps = 3000;
  WC_PathStatus st = wc_path_start();
  if (st != WC_PATH_OK && st != WC_PATH_ERR_ALREADY) return st;
  return wc_path_go(go_steps);
}

WC_PathStatus wc_path_stop(WC_PathSnapshot *out_opt) {
  if (!gHaveHost) return WC_PATH_ERR_NO_HOST;
  if (gPhase != WC_PATH_RECORDING) {
    set_hint("没有进行中的录制");
    if (out_opt) wc_path_snapshot(out_opt);
    return WC_PATH_ERR_NOT_ACTIVE;
  }

  host_direct("StopTraceRecording");
  host_direct("TraceSetStepFilter none");
  gPhase = WC_PATH_IDLE;

  const int bytes = file_size_bytes(gTracePath);
  WC_PathStatus st = WC_PATH_OK;
  if (gGoBatches == 0 || (bytes >= 0 && bytes < 512)) {
    set_hint("【空 Trace】只开录、没灌步。文件几乎是空壳——请再开录后点「灌步」。");
# ifdef _WIN64
    host_log("[wc_path] 【问题】.trace64 几乎为空（未灌步）。");
# else
    host_log("[wc_path] 【问题】.trace32 几乎为空（未灌步）。");
# endif
    host_log("[wc_path] 【你该怎么做】开录 → 灌步 → 停；不要只开录就停");
    st = WC_PATH_ERR_EMPTY_TRACE;
  } else {
    char hint[256];
    sprintf_s(hint, "已停止。文件约 %d 字节；可在 Trace 视图 Open。", bytes >= 0 ? bytes : 0);
    set_hint(hint);
    host_log(hint);
    host_log(gTracePath);
  }

  if (out_opt) wc_path_snapshot(out_opt);
  return st;
}

} /* extern "C" */
