/*
 * ForgeLab (CE-compatible) thin plugin — WindowCommon PE summary.
 * Build: see plugins/forgelab/build.bat
 * Expects sibling checkout:  <code>/ForgeLab  and  <code>/WindowCommon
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
  /* ReadProcessMemory field is pointer-to-function-pointer (CE SDK). */
  return (*Exported.ReadProcessMemory)(h, (LPCVOID)address, buf, size, &got) && got == size;
}

static BOOL __stdcall memorybrowser_wc_pe(UINT_PTR *disassembleraddress,
                                          UINT_PTR *selected_disassembler_address,
                                          UINT_PTR *hexviewaddress) {
  UINT_PTR base;
  unsigned char hdr[4096];
  WC_PeInfo info;
  WC_PeStatus st;
  char msg[768];
  char summary[512];
  (void)disassembleraddress;
  (void)selected_disassembler_address;

  base = hexviewaddress ? *hexviewaddress : 0;
  if (base == 0) {
    Exported.ShowMessage("WindowCommon: hex view address is 0. Go to MZ first.");
    return FALSE;
  }

  memset(hdr, 0, sizeof(hdr));
  if (!read_target(base, hdr, sizeof(hdr))) {
    Exported.ShowMessage("WindowCommon: failed to read 4KB at selection (Open process/file first).");
    return FALSE;
  }

  st = wc_pe_parse_memory(hdr, sizeof(hdr), &info);
  if (st != WC_PE_OK) {
    sprintf_s(msg, sizeof(msg), "WindowCommon: parse failed: %s", wc_pe_status_string(st));
    Exported.ShowMessage(msg);
    return FALSE;
  }

  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) {
    Exported.ShowMessage("WindowCommon: format failed");
    return FALSE;
  }

  sprintf_s(msg, sizeof(msg),
            "%s\nMZ at: 0x%llX\nentry_va(mapped approx): 0x%llX\n",
            summary, (unsigned long long)base,
            (unsigned long long)(base + (UINT_PTR)info.entry_point_rva));
  Exported.ShowMessage(msg);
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

  Exported.ShowMessage("WindowCommon PE plugin enabled");
  return TRUE;
}

BOOL __stdcall CEPlugin_DisablePlugin(void) {
  return TRUE;
}
