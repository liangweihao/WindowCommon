/*
 * ForgeLab thin plugin — WindowCommon PE summary.
 * Tries hexview address, then page-walk back for MZ.
 */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "flpluginsdk.h"
#include "WindowCommon/wc_pe.h"

static int selfid;
static int memorybrowserpluginid = -1;
static ExportedFunctions Exported;

static BOOL read_target(UINT_PTR address, void *buf, size_t size) {
  SIZE_T got = 0;
  HANDLE h;
  if (!Exported.ReadProcessMemory || !Exported.OpenedProcessHandle) return FALSE;
  h = *Exported.OpenedProcessHandle;
  if (!h) return FALSE;
  return (*Exported.ReadProcessMemory)(h, (LPCVOID)address, buf, size, &got) && got == size;
}

static BOOL try_parse_at(UINT_PTR base, char *msg, size_t msg_sz) {
  unsigned char hdr[4096];
  WC_PeInfo info;
  WC_PeStatus st;
  char summary[512];

  memset(hdr, 0, sizeof(hdr));
  if (!read_target(base, hdr, sizeof(hdr))) {
    if (msg && msg_sz)
      sprintf_s(msg, msg_sz, "WindowCommon: read failed at 0x%llX (open process/file first)",
                (unsigned long long)base);
    return FALSE;
  }
  if (!wc_pe_looks_like_mz(hdr, sizeof(hdr))) {
    if (msg && msg_sz)
      sprintf_s(msg, msg_sz, "WindowCommon: not MZ at 0x%llX (first=%02X %02X)",
                (unsigned long long)base, hdr[0], hdr[1]);
    return FALSE;
  }

  st = wc_pe_parse_memory(hdr, sizeof(hdr), &info);
  if (st != WC_PE_OK) {
    if (msg && msg_sz)
      sprintf_s(msg, msg_sz, "WindowCommon: parse failed: %s", wc_pe_status_string(st));
    return FALSE;
  }

  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) return FALSE;
  sprintf_s(msg, msg_sz,
            "%s\nMZ at: 0x%llX\nentry_va(mapped approx): 0x%llX\n", summary,
            (unsigned long long)base,
            (unsigned long long)(base + (UINT_PTR)info.entry_point_rva));
  Exported.ShowMessage(msg);
  return TRUE;
}

static BOOL __stdcall memorybrowser_wc_pe(UINT_PTR *disassembleraddress,
                                          UINT_PTR *selected_disassembler_address,
                                          UINT_PTR *hexviewaddress) {
  UINT_PTR base;
  UINT_PTR page;
  char msg[800];
  int i;
  (void)disassembleraddress;
  (void)selected_disassembler_address;

  base = 0;
  if (hexviewaddress) base = *hexviewaddress;
  if ((base == 0) && selected_disassembler_address && (*selected_disassembler_address != 0))
    base = *selected_disassembler_address;
  /* Open File may map the PE at VA 0 — MZ at 00000000 is valid; do not reject base==0. */

  if (try_parse_at(base, msg, sizeof(msg))) return FALSE;

  /* Page-walk back for MZ (Open File / mid-module selection). */
  page = base & ~(UINT_PTR)0xFFF;
  for (i = 0; i < 256; i++) {
    if (try_parse_at(page, msg, sizeof(msg))) return FALSE;
    if (page < 0x1000) break;
    page -= 0x1000;
  }

  Exported.ShowMessage(
      "WindowCommon: no MZ near this address.\n"
      "Go to PE mapping base (Open File start / module ImageBase), then retry.\n"
      "JIT/heap code regions have no MZ.");
  return FALSE;
}

BOOL APIENTRY DllMain(HANDLE hModule, DWORD reason, LPVOID reserved) {
  (void)hModule;
  (void)reason;
  (void)reserved;
  return TRUE;
}

BOOL __stdcall CEPlugin_GetVersion(PPluginVersion pv, int sizeofpluginversion) {
  (void)sizeofpluginversion;
  pv->version = FLSDK_VERSION;
  pv->pluginname = "WindowCommon PE (safe header)";
  return TRUE;
}

BOOL __stdcall CEPlugin_InitializePlugin(PExportedFunctions ef, int pluginid) {
  MEMORYVIEWPLUGIN_INIT init1;

  selfid = pluginid;
  Exported = *ef;
  if (Exported.sizeofExportedFunctions != sizeof(Exported)) return FALSE;

  init1.name = "WindowCommon: PE summary here";
  init1.callbackroutine = memorybrowser_wc_pe;
  init1.shortcut = "Ctrl+Shift+P";
  memorybrowserpluginid = Exported.RegisterFunction(pluginid, ptMemoryView, &init1);
  if (memorybrowserpluginid == -1) {
    Exported.ShowMessage("WindowCommon: failed to register Memory View menu");
    return FALSE;
  }

  /* No startup popup — only show UI when the user invokes the menu. */
  return TRUE;
}

BOOL __stdcall CEPlugin_DisablePlugin(void) { return TRUE; }
