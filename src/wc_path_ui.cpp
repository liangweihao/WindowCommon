#include "WindowCommon/wc_path.h"
#include "WindowCommon/wc_api.h"

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#  include <shellapi.h>
#  include <stdio.h>
#  include <string.h>

/*
 * Source is compiled /utf-8. Use *W APIs + UTF-8→WCHAR for user-visible strings.
 */

extern "C" {

enum {
  IDC_STATUS = 1001,
  IDC_START = 1002,
  IDC_GO = 1003,
  IDC_STOP = 1004,
  IDC_OPEN = 1005,
  IDC_API_LIST = 1006,
  IDC_API_ON = 1007,
  IDC_API_OFF = 1008,
  IDC_API_CLEAR = 1009,
  IDT_REFRESH = 2001
};

static HWND gHwndPanel = nullptr;
static HWND gHwndStatus = nullptr;
static HWND gHwndApiList = nullptr;
static void (*gOpenTraceFn)(const char *path) = nullptr;

void wc_path_ui_set_open_trace_fn(void (*fn)(const char *path)) { gOpenTraceFn = fn; }

static void Utf8ToWide(const char *u8, wchar_t *out, int outc) {
  if (!out || outc < 1) return;
  out[0] = 0;
  if (!u8) return;
  MultiByteToWideChar(CP_UTF8, 0, u8, -1, out, outc);
}

static void request_open_trace(const char *path) {
  if (gOpenTraceFn) {
    gOpenTraceFn(path);
    return;
  }
  if (!path || !path[0]) return;
  char args[320];
  sprintf_s(args, "/select,\"%s\"", path);
  ShellExecuteA(nullptr, "open", "explorer.exe", args, nullptr, SW_SHOWNORMAL);
}

static void refresh_api_list() {
  if (!gHwndApiList) return;
  SendMessageW(gHwndApiList, LB_RESETCONTENT, 0, 0);
  WC_ApiSnapshot as = {};
  wc_api_snapshot(&as);
  for (int i = 0; i < as.ring_count; ++i) {
    WC_ApiEvent ev = {};
    if (!wc_api_event_at(i, &ev)) continue;
    char line[220];
    wc_api_format_event_line(&ev, line, (int)sizeof(line));
    wchar_t w[220];
    Utf8ToWide(line, w, 220);
    SendMessageW(gHwndApiList, LB_ADDSTRING, 0, (LPARAM)w);
  }
  if (as.ring_count > 0)
    SendMessageW(gHwndApiList, LB_SETTOPINDEX, (WPARAM)(as.ring_count - 1), 0);
}

static void refresh_status() {
  WC_PathSnapshot snap = {};
  wc_path_snapshot(&snap);
  WC_ApiSnapshot as = {};
  wc_api_snapshot(&as);

  char buf[1100];
  const char *phase = snap.phase == WC_PATH_RECORDING ? u8"指令录制中" : u8"指令空闲";
  const char *apiPhase = as.phase == WC_API_RECORDING ? u8"API录制中" : u8"API空闲";
  const char *sizeTxt = u8"未知";
  char sizeBuf[48];
  if (snap.trace_bytes >= 0) {
    if (snap.trace_bytes < 512)
      sizeTxt = u8"几乎为空 ⚠";
    else {
      sprintf_s(sizeBuf, u8"%d 字节", snap.trace_bytes);
      sizeTxt = sizeBuf;
    }
  }
  sprintf_s(buf,
            u8"【指令 Trace】%s · 灌步批 %d / 步 %d · 文件 %s\r\n"
            u8"提示：%s\r\n"
            u8"\r\n"
            u8"【API 流水 CAP-A】%s · 已捕获 %d · 探针 %d/%d · 命中/过滤 %d/%d\r\n"
            u8"提示：%s\r\n"
            u8"\r\n"
            u8"停不住时用「开API录」：点界面触发文件/窗口/网络等 API 后「停API」。",
            phase, snap.go_batches, snap.go_steps_requested, sizeTxt,
            snap.last_hint[0] ? snap.last_hint : u8"(无)", apiPhase, as.event_count, as.bp_ok,
            as.bp_fail, as.hit_raw, as.hit_skipped,
            as.last_hint[0] ? as.last_hint : u8"(无)");

  wchar_t wbuf[1100];
  Utf8ToWide(buf, wbuf, 1100);
  if (gHwndStatus) SetWindowTextW(gHwndStatus, wbuf);
  refresh_api_list();
}

static void layout_controls(HWND hwnd) {
  RECT rc;
  GetClientRect(hwnd, &rc);
  const int pad = 8;
  const int btnH = 26;
  const int row1Y = rc.bottom - pad - btnH * 2 - 6;
  const int row2Y = rc.bottom - pad - btnH;
  const int btnW = (rc.right - pad * 5) / 4;
  int x = pad;
  HWND h;
  h = GetDlgItem(hwnd, IDC_START);
  if (h) MoveWindow(h, x, row1Y, btnW, btnH, TRUE);
  x += btnW + pad;
  h = GetDlgItem(hwnd, IDC_GO);
  if (h) MoveWindow(h, x, row1Y, btnW, btnH, TRUE);
  x += btnW + pad;
  h = GetDlgItem(hwnd, IDC_STOP);
  if (h) MoveWindow(h, x, row1Y, btnW, btnH, TRUE);
  x += btnW + pad;
  h = GetDlgItem(hwnd, IDC_OPEN);
  if (h) MoveWindow(h, x, row1Y, btnW, btnH, TRUE);

  x = pad;
  const int apiBtnW = (rc.right - pad * 4) / 3;
  h = GetDlgItem(hwnd, IDC_API_ON);
  if (h) MoveWindow(h, x, row2Y, apiBtnW, btnH, TRUE);
  x += apiBtnW + pad;
  h = GetDlgItem(hwnd, IDC_API_OFF);
  if (h) MoveWindow(h, x, row2Y, apiBtnW, btnH, TRUE);
  x += apiBtnW + pad;
  h = GetDlgItem(hwnd, IDC_API_CLEAR);
  if (h) MoveWindow(h, x, row2Y, apiBtnW, btnH, TRUE);

  const int topH = 130;
  const int listTop = pad + topH + pad;
  const int listBot = row1Y - pad;
  if (gHwndStatus) MoveWindow(gHwndStatus, pad, pad, rc.right - pad * 2, topH, TRUE);
  if (gHwndApiList && listBot > listTop)
    MoveWindow(gHwndApiList, pad, listTop, rc.right - pad * 2, listBot - listTop, TRUE);
}

static LRESULT CALLBACK PathWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  switch (msg) {
    case WM_CREATE: {
      HINSTANCE hi = ((LPCREATESTRUCT)lParam)->hInstance;
      CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                      WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL |
                          WS_VSCROLL,
                      10, 10, 500, 120, hwnd, (HMENU)(intptr_t)IDC_STATUS, hi, nullptr);
      gHwndStatus = GetDlgItem(hwnd, IDC_STATUS);
      CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                      WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOTIFY,
                      10, 140, 500, 200, hwnd, (HMENU)(intptr_t)IDC_API_LIST, hi, nullptr);
      gHwndApiList = GetDlgItem(hwnd, IDC_API_LIST);

      CreateWindowW(L"BUTTON", L"开录并灌", WS_CHILD | WS_VISIBLE, 10, 360, 100, 26, hwnd,
                    (HMENU)(intptr_t)IDC_START, hi, nullptr);
      CreateWindowW(L"BUTTON", L"再灌 3000", WS_CHILD | WS_VISIBLE, 120, 360, 100, 26, hwnd,
                    (HMENU)(intptr_t)IDC_GO, hi, nullptr);
      CreateWindowW(L"BUTTON", L"停Trace", WS_CHILD | WS_VISIBLE, 230, 360, 100, 26, hwnd,
                    (HMENU)(intptr_t)IDC_STOP, hi, nullptr);
      CreateWindowW(L"BUTTON", L"打开Trace", WS_CHILD | WS_VISIBLE, 340, 360, 100, 26, hwnd,
                    (HMENU)(intptr_t)IDC_OPEN, hi, nullptr);

      CreateWindowW(L"BUTTON", L"开API录", WS_CHILD | WS_VISIBLE, 10, 392, 140, 26, hwnd,
                    (HMENU)(intptr_t)IDC_API_ON, hi, nullptr);
      CreateWindowW(L"BUTTON", L"停API", WS_CHILD | WS_VISIBLE, 160, 392, 140, 26, hwnd,
                    (HMENU)(intptr_t)IDC_API_OFF, hi, nullptr);
      CreateWindowW(L"BUTTON", L"清空列表", WS_CHILD | WS_VISIBLE, 310, 392, 140, 26, hwnd,
                    (HMENU)(intptr_t)IDC_API_CLEAR, hi, nullptr);

      SetTimer(hwnd, IDT_REFRESH, 400, nullptr);
      refresh_status();
      return 0;
    }
    case WM_TIMER:
      if (wParam == IDT_REFRESH) refresh_status();
      return 0;
    case WM_SIZE:
      layout_controls(hwnd);
      return 0;
    case WM_COMMAND: {
      const int id = LOWORD(wParam);
      if (id == IDC_START) {
        wc_path_start_and_go(3000);
        refresh_status();
      } else if (id == IDC_GO) {
        wc_path_go(3000);
        refresh_status();
      } else if (id == IDC_STOP) {
        WC_PathSnapshot snap = {};
        wc_path_stop(&snap);
        refresh_status();
        if (snap.trace_bytes >= 0 && snap.trace_bytes < 512) {
          MessageBoxW(hwnd,
                      L"指令 Trace 几乎为空。\n"
                      L"停不住时请改用「开API录」。",
                      L"路径追踪", MB_OK | MB_ICONWARNING);
        }
      } else if (id == IDC_OPEN) {
        WC_PathSnapshot snap = {};
        wc_path_snapshot(&snap);
        if (!snap.trace_path[0]) {
          MessageBoxW(hwnd, L"还没有 Trace 文件。", L"路径追踪", MB_OK);
        } else if (snap.trace_bytes >= 0 && snap.trace_bytes < 512) {
          MessageBoxW(hwnd, L"文件几乎为空。", L"路径追踪", MB_OK | MB_ICONWARNING);
        } else {
          request_open_trace(snap.trace_path);
        }
        refresh_status();
      } else if (id == IDC_API_ON) {
        /* Avoid instruction ticnd fighting API probes (looks like endless flicker). */
        WC_PathSnapshot ps = {};
        wc_path_snapshot(&ps);
        if (ps.phase == WC_PATH_RECORDING) wc_path_stop(nullptr);
        wc_api_start();
        refresh_status();
      } else if (id == IDC_API_OFF) {
        wc_api_stop();
        refresh_status();
      } else if (id == IDC_API_CLEAR) {
        wc_api_clear_events();
        refresh_status();
      }
      return 0;
    }
    case WM_CLOSE:
      DestroyWindow(hwnd);
      return 0;
    case WM_DESTROY:
      KillTimer(hwnd, IDT_REFRESH);
      if (gHwndPanel == hwnd) gHwndPanel = nullptr;
      gHwndStatus = nullptr;
      gHwndApiList = nullptr;
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int wc_path_ui_show(void *hwnd_parent) {
  if (gHwndPanel && IsWindow(gHwndPanel)) {
    SetForegroundWindow(gHwndPanel);
    refresh_status();
    return 1;
  }

  HINSTANCE hi = GetModuleHandleW(nullptr);
  WNDCLASSW wc = {};
  wc.lpfnWndProc = PathWndProc;
  wc.hInstance = hi;
  wc.lpszClassName = L"WcPathTracePanel";
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  RegisterClassW(&wc);

  gHwndPanel = CreateWindowExW(
      WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"WcPathTracePanel",
      L"路径追踪 · 指令 + API流水 (WindowCommon)",
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_VISIBLE, CW_USEDEFAULT,
      CW_USEDEFAULT, 560, 480, (HWND)hwnd_parent, nullptr, hi, nullptr);
  if (!gHwndPanel) return 0;
  ShowWindow(gHwndPanel, SW_SHOW);
  UpdateWindow(gHwndPanel);
  return 1;
}

} /* extern "C" */

#else
extern "C" int wc_path_ui_show(void *) { return 0; }
extern "C" void wc_path_ui_set_open_trace_fn(void (*)(const char *)) {}
#endif
