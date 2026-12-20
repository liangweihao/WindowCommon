#pragma once

/*
 * WindowCommon CAP-A — API call timeline (drltrace-class UX; debugger IAT/BP impl).
 * Default filter: only_from_app (caller in main module). Host plants BPs.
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

#define WC_API_MAX_EVENTS 512
#define WC_API_NAME_LEN 80
#define WC_API_HINT_LEN 256
#define WC_API_PREVIEW_LEN 96

typedef enum WC_ApiStatus {
  WC_API_OK = 0,
  WC_API_ERR_NULL = 1,
  WC_API_ERR_NO_HOST = 2,
  WC_API_ERR_NOT_DEBUGGING = 3,
  WC_API_ERR_ALREADY = 4,
  WC_API_ERR_NOT_ACTIVE = 5,
  WC_API_ERR_HOST = 6
} WC_ApiStatus;

typedef enum WC_ApiPhase {
  WC_API_IDLE = 0,
  WC_API_RECORDING = 1
} WC_ApiPhase;

typedef struct WC_ApiEvent {
  uint32_t seq;
  uint32_t tick_ms;
  uint64_t ret_addr;
  char api[WC_API_NAME_LEN];      /* e.g. kernel32.CreateFileW */
  char from_mod[WC_API_NAME_LEN]; /* caller module basename */
  char path[WC_API_HINT_LEN];     /* CreateFile 路径等旁注；可空 */
  uint64_t handle;                /* Read/Write 句柄；Create 为 0 */
  uint32_t byte_n;                /* 请求读写字节数（入口） */
  uint32_t preview_n;             /* preview 有效长度 */
  unsigned char preview[WC_API_PREVIEW_LEN]; /* 缓冲前缀（入口时可读） */
} WC_ApiEvent;

/** One whitelist entry: module + export name (ASCII). */
typedef struct WC_ApiProbe {
  const char *module; /* e.g. "kernel32" */
  const char *api;    /* e.g. "CreateFileW" */
} WC_ApiProbe;

typedef struct WC_ApiHostOps {
  void *userdata;
  int (*is_debugging)(void *userdata);
  /** Plant or remove one API breakpoint. enable=1 set, 0 clear. */
  int (*set_api_bp)(void *userdata, const char *module, const char *api, int enable);
  /** Optional: apply only_from_app condition after bp set. */
  int (*set_api_bp_only_main)(void *userdata, const char *module, const char *api);
  /** Remove every CAP-A armed breakpoint by address (required on stop). */
  void (*clear_all_api_bps)(void *userdata);
  void (*log)(void *userdata, const char *line);
  /** After a hit pause: resume debuggee (async ok). */
  int (*resume)(void *userdata);
} WC_ApiHostOps;

typedef struct WC_ApiSnapshot {
  WC_ApiPhase phase;
  int event_count; /* total accepted since start (may > ring size) */
  int ring_count;  /* how many readable via wc_api_event_at */
  int bp_ok;
  int bp_fail;
  int hit_raw;     /* CB hits on armed addrs */
  int hit_skipped; /* filtered (not from main/user) */
  char last_hint[WC_API_HINT_LEN];
} WC_ApiSnapshot;

WC_API const char *wc_api_status_string(WC_ApiStatus st);
WC_API void wc_api_set_host(const WC_ApiHostOps *ops);

/** Default classroom whitelist (static table). count out optional. */
WC_API const WC_ApiProbe *wc_api_default_probes(int *count_out);
/** 文件读写监控白名单：CreateFile/Read/Write/Delete（kernel32+kernelbase）。 */
WC_API const WC_ApiProbe *wc_api_file_io_probes(int *count_out);

WC_API WC_ApiStatus wc_api_start(void);
/** 只挂文件类探针；接受任意模块调用（不过滤主模块）；供运行中文件监控。 */
WC_API WC_ApiStatus wc_api_start_file_io(void);
WC_API WC_ApiStatus wc_api_stop(void);
WC_API void wc_api_clear_events(void);
WC_API void wc_api_snapshot(WC_ApiSnapshot *out);
/** 当前是否文件监控模式（start_file_io）。 */
WC_API int wc_api_is_file_io_mode(void);

/**
 * Host calls on CB_BREAKPOINT when addr matches an armed probe.
 * Software only_from_app: pass from_is_main nonzero to accept; 0 = skip+resume.
 * 文件监控模式忽略 from_is_main。
 * Returns nonzero if event accepted into the ring.
 */
WC_API int wc_api_on_hit(const char *api_name, uint64_t ret_addr, const char *from_mod,
                         int from_is_main);
/** 同 on_hit，可附路径旁注（CreateFileW 解码结果）。path 可空。 */
WC_API int wc_api_on_hit_ex(const char *api_name, uint64_t ret_addr, const char *from_mod,
                            int from_is_main, const char *path);
/**
 * 文件深监控：路径/句柄 + 请求长度 + 缓冲预览（preview 可空；preview_n 上限 WC_API_PREVIEW_LEN）。
 */
WC_API int wc_api_on_hit_detail(const char *api_name, uint64_t ret_addr, const char *from_mod,
                                int from_is_main, const char *path, uint64_t handle,
                                uint32_t byte_n, const unsigned char *preview, uint32_t preview_n);

/** Index 0 = oldest in ring, ring_count-1 = newest. */
WC_API int wc_api_event_at(int index, WC_ApiEvent *out);

/** Format one line into buf (UTF-8). */
WC_API int wc_api_format_event_line(const WC_ApiEvent *ev, char *buf, int bufc);

#ifdef __cplusplus
}
#endif
