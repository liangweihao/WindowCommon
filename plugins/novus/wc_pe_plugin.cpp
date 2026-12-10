/*
 * NovusDbg (x64dbg-compatible) thin plugin — WindowCommon PE summary.
 * Build: plugins/novus/build.bat
 * Relative core: ..\..\..  (WindowCommon root)
 */
#include "_plugins.h"

#include <stdio.h>
#include <string.h>

#include "WindowCommon/wc_pe.h"

static int gPluginHandle = 0;
enum { MENU_PE_AT_SEL = 1 };

static void PeAtSelection() {
  if (!DbgIsDebugging()) {
    _plugin_logputs("[WindowCommon] not debugging / no module loaded");
    return;
  }

  SELECTIONDATA sel = {};
  if (!GuiSelectionGet(GUI_DISASSEMBLY, &sel)) {
    _plugin_logputs("[WindowCommon] no disassembly selection");
    return;
  }

  duint base = DbgMemFindBaseAddr(sel.start, nullptr);
  if (!base) base = sel.start;

  unsigned char hdr[4096];
  memset(hdr, 0, sizeof(hdr));
  if (!DbgMemRead(base, hdr, sizeof(hdr))) {
    _plugin_logprintf("[WindowCommon] DbgMemRead failed at %p\n", (void *)base);
    return;
  }

  WC_PeInfo info = {};
  WC_PeStatus st = wc_pe_parse_memory(hdr, sizeof(hdr), &info);
  if (st != WC_PE_OK) {
    _plugin_logprintf("[WindowCommon] parse failed: %s\n", wc_pe_status_string(st));
    return;
  }

  char summary[512];
  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) return;
  _plugin_logputs(summary);
  _plugin_logprintf("[WindowCommon] MZ at %p  entry_va(mapped) %p\n", (void *)base,
                    (void *)(base + (duint)info.entry_point_rva));
}

extern "C" __declspec(dllexport) bool pluginit(PLUG_INITSTRUCT *initStruct) {
  initStruct->pluginVersion = 1;
  initStruct->sdkVersion = PLUG_SDKVERSION;
  strncpy_s(initStruct->pluginName, "WindowCommonPe", _TRUNCATE);
  gPluginHandle = initStruct->pluginHandle;
  return true;
}

extern "C" __declspec(dllexport) bool plugstop() { return true; }

extern "C" __declspec(dllexport) void plugsetup(PLUG_SETUPSTRUCT *setupStruct) {
  _plugin_menuaddentry(setupStruct->hMenu, MENU_PE_AT_SEL, "WindowCommon: PE summary at module");
}

extern "C" __declspec(dllexport) void CBMENUENTRY(CBTYPE, PLUG_CB_MENUENTRY *info) {
  if (info->hEntry == MENU_PE_AT_SEL) PeAtSelection();
}
