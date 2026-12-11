#pragma once

/*
 * WindowCommon Path Trace session (B1) — host-agnostic core + optional Win32 UI.
 * Host (Novus/x64dbg plugin) injects WC_PathHostOps; UI never calls Dbg* directly.
 */

#include <stddef.h>
#include <stdint.h>

#if defined(WC_STATIC)
#  define WC_API
#elif defined(_WIN32)
#  ifdef WC_BUILD_DLL
#    define WC_API __declspec(dllexport)
#  else
#    define WC_API __declspec(dllimport)
#  endif
#else
#  define WC_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum WC_PathStatus {
  WC_PATH_OK = 0,
  WC_PATH_ERR_NULL = 1,
  WC_PATH_ERR_NO_HOST = 2,
  WC_PATH_ERR_NOT_DEBUGGING = 3,
  WC_PATH_ERR_ALREADY = 4,
  WC_PATH_ERR_NOT_ACTIVE = 5,
  WC_PATH_ERR_HOST_CMD = 6,
  WC_PATH_ERR_EMPTY_TRACE = 7 /* stop with no pathgo — still OK session end, warn UI */
} WC_PathStatus;

typedef enum WC_PathPhase {
  WC_PATH_IDLE = 0,
  WC_PATH_RECORDING = 1
} WC_PathPhase;

/** Host bridge — filled by thin Novus/ForgeLab plugin. */
typedef struct WC_PathHostOps {
  void *userdata;
  /** Sync command (StartTraceRecording, Stop, TraceSetStepFilter). Return nonzero = ok. */
  int (*exec_direct)(void *userdata, const char *cmd);
  /** Async long-running (ticnd). Return nonzero = queued. */
  int (*exec_async)(void *userdata, const char *cmd);
  /** Nonzero if a debuggee is attached. */
  int (*is_debugging)(void *userdata);
  /** Nonzero if debuggee is running (not paused). Optional; NULL = skip check. */
  int (*is_running)(void *userdata);
  /** Optional: request pause (DebugPause). Used before 灌步 if running. */
  int (*request_pause)(void *userdata);
  /** Log line to host (plugin log / console). */
  void (*log)(void *userdata, const char *line);
  /** Optional: open .trace64 in host Trace view. May be NULL. */
  void (*open_trace_file)(void *userdata, const char *path);
} WC_PathHostOps;

typedef struct WC_PathSnapshot {
  WC_PathPhase phase;
  int go_steps_requested;
  int go_batches;
  char trace_path[260];
  int trace_bytes; /* -1 unknown; 0..small = empty shell */
  char last_hint[256];
} WC_PathSnapshot;

WC_API const char *wc_path_status_string(WC_PathStatus st);

/** Install/replace host ops (required before start). Pass NULL to clear. */
WC_API void wc_path_set_host(const WC_PathHostOps *ops);

WC_API WC_PathStatus wc_path_start(void);
WC_API WC_PathStatus wc_path_go(int max_steps);
/** start + one go batch (classroom default). go_steps<=0 → 3000. */
WC_API WC_PathStatus wc_path_start_and_go(int go_steps);
WC_API WC_PathStatus wc_path_stop(WC_PathSnapshot *out_opt);
WC_API void wc_path_snapshot(WC_PathSnapshot *out);

/**
 * Show modeless Win32 path panel (开录 / 灌步 / 停).
 * parent may be NULL. Returns nonzero if window shown.
 * Requires wc_path_set_host first. Non-blocking (host message pump).
 */
WC_API int wc_path_ui_show(void *hwnd_parent);

/** Optional: host opens .trace64 in Trace view (else explorer /select). */
WC_API void wc_path_ui_set_open_trace_fn(void (*fn)(const char *path));

#ifdef __cplusplus
}
#endif
