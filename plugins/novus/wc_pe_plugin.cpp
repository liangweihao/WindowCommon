/*
 * NovusDbg thin plugin — WindowCommon PE summary.
 * Finds MZ at module base / main module / page-walk from selection.
 */
#include "_plugins.h"

#include <stdio.h>
#include <string.h>

#include "WindowCommon/wc_pe.h"

static int gPluginHandle = 0;
enum { MENU_PE_AT_SEL = 1 };

static bool TryParseAt(duint base, char *why, size_t why_sz) {
  unsigned char hdr[4096];
  memset(hdr, 0, sizeof(hdr));
  if (!DbgMemRead(base, hdr, sizeof(hdr))) {
    if (why && why_sz)
      sprintf_s(why, why_sz, "DbgMemRead failed at %p", (void *)base);
    return false;
  }
  if (!wc_pe_looks_like_mz(hdr, sizeof(hdr))) {
    if (why && why_sz)
      sprintf_s(why, why_sz, "not MZ at %p (first=%02X %02X)", (void *)base, hdr[0],
                hdr[1]);
    return false;
  }

  WC_PeInfo info = {};
  WC_PeStatus st = wc_pe_parse_memory(hdr, sizeof(hdr), &info);
  if (st != WC_PE_OK) {
    if (why && why_sz)
      sprintf_s(why, why_sz, "parse failed at %p: %s", (void *)base, wc_pe_status_string(st));
    return false;
  }

  char summary[512];
  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) return false;
  _plugin_logputs(summary);
  _plugin_logprintf("[WindowCommon] MZ at %p  entry_va(mapped) %p\n", (void *)base,
                    (void *)(base + (duint)info.entry_point_rva));
  return true;
}

/* Walk back page-aligned from addr looking for MZ (max 256 pages). */
static bool TryWalkBackForMz(duint addr) {
  duint page = addr & ~(duint)0xFFF;
  char why[128];
  for (int i = 0; i < 256; ++i) {
    if (TryParseAt(page, why, sizeof(why))) return true;
    if (page < 0x1000) break;
    page -= 0x1000;
  }
  return false;
}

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

  char why[160];
  duint modBase = DbgMemFindBaseAddr(sel.start, nullptr);
  duint mainBase = DbgValFromString("mod.main()");

  _plugin_logprintf("[WindowCommon] sel=%p modBase=%p main=%p\n", (void *)sel.start,
                    (void *)modBase, (void *)mainBase);

  if (modBase && TryParseAt(modBase, why, sizeof(why))) return;
  if (mainBase && mainBase != modBase && TryParseAt(mainBase, why, sizeof(why))) return;
  if (TryParseAt(sel.start, why, sizeof(why))) return;
  if (TryWalkBackForMz(sel.start)) return;

  _plugin_logputs(
      "[WindowCommon] no MZ found near selection. Select inside a real PE module "
      "(not JIT/heap), or go to mod.main() first.");
  if (modBase)
    _plugin_logprintf("[WindowCommon] last hint: %s\n", why);
}

extern "C" __declspec(dllexport) bool pluginit(PLUG_INITSTRUCT *initStruct) {
  initStruct->pluginVersion = 2;
  initStruct->sdkVersion = PLUG_SDKVERSION;
  strncpy_s(initStruct->pluginName, "PE摘要(WindowCommon)", _TRUNCATE);
  gPluginHandle = initStruct->pluginHandle;
  return true;
}

extern "C" __declspec(dllexport) bool plugstop() { return true; }

extern "C" __declspec(dllexport) void plugsetup(PLUG_SETUPSTRUCT *setupStruct) {
  _plugin_menuaddentry(setupStruct->hMenu, MENU_PE_AT_SEL, "看当前模块 PE 摘要");
  _plugin_logputs("[WindowCommon] 已加载：插件菜单 →「PE摘要(WindowCommon)」→ 看当前模块 PE 摘要");
}

extern "C" __declspec(dllexport) void CBMENUENTRY(CBTYPE, PLUG_CB_MENUENTRY *info) {
  if (info->hEntry == MENU_PE_AT_SEL) PeAtSelection();
}
