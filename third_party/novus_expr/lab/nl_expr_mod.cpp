#include "nl_expr_mod.h"

#include "TitanEngine.h"

#include <Psapi.h>

#include <cstring>
#include <vector>

namespace {

HANDLE debugProcess() {
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  return (pi && pi->hProcess) ? pi->hProcess : nullptr;
}

bool enumMods(HANDLE hProcess, std::vector<HMODULE>* out) {
  if (!hProcess || !out) return false;
  out->resize(512);
  DWORD needed = 0;
  if (!EnumProcessModules(hProcess, out->data(), static_cast<DWORD>(out->size() * sizeof(HMODULE)),
                          &needed) ||
      needed == 0) {
    return false;
  }
  out->resize(needed / sizeof(HMODULE));
  return !out->empty();
}

bool modNameMatch(HANDLE hProcess, HMODULE mod, const char* want) {
  if (!want || !*want) return false;
  char base[MAX_PATH] = {};
  char path[MAX_PATH] = {};
  GetModuleBaseNameA(hProcess, mod, base, MAX_PATH);
  GetModuleFileNameExA(hProcess, mod, path, MAX_PATH);
  if (_stricmp(base, want) == 0) return true;
  // allow "kernel32" vs "kernel32.dll"
  char wantDll[MAX_PATH] = {};
  std::snprintf(wantDll, sizeof(wantDll), "%s.dll", want);
  if (_stricmp(base, wantDll) == 0) return true;
  // basename of path
  const char* slash = strrchr(path, '\\');
  const char* file = slash ? slash + 1 : path;
  if (_stricmp(file, want) == 0 || _stricmp(file, wantDll) == 0) return true;
  return false;
}

}  // namespace

duint NlModMainBase() {
  HANDLE h = debugProcess();
  if (!h) return 0;
  std::vector<HMODULE> mods;
  if (!enumMods(h, &mods)) return 0;
  return static_cast<duint>(reinterpret_cast<uintptr_t>(mods[0]));
}

duint NlModBaseFromAddr(duint addr) {
  HANDLE h = debugProcess();
  if (!h || addr == 0) return 0;
  std::vector<HMODULE> mods;
  if (!enumMods(h, &mods)) return 0;
  for (HMODULE m : mods) {
    MODULEINFO mi{};
    if (!GetModuleInformation(h, m, &mi, sizeof(mi))) continue;
    const duint base = static_cast<duint>(reinterpret_cast<uintptr_t>(mi.lpBaseOfDll));
    const duint end = base + static_cast<duint>(mi.SizeOfImage);
    if (addr >= base && addr < end) return base;
  }
  return 0;
}

duint NlModSizeFromAddr(duint addr) {
  HANDLE h = debugProcess();
  if (!h || addr == 0) return 0;
  std::vector<HMODULE> mods;
  if (!enumMods(h, &mods)) return 0;
  for (HMODULE m : mods) {
    MODULEINFO mi{};
    if (!GetModuleInformation(h, m, &mi, sizeof(mi))) continue;
    const duint base = static_cast<duint>(reinterpret_cast<uintptr_t>(mi.lpBaseOfDll));
    const duint end = base + static_cast<duint>(mi.SizeOfImage);
    if (addr >= base && addr < end) return static_cast<duint>(mi.SizeOfImage);
  }
  return 0;
}

duint NlModBaseFromName(const char* name) {
  HANDLE h = debugProcess();
  if (!h || !name || !*name) return 0;
  std::vector<HMODULE> mods;
  if (!enumMods(h, &mods)) return 0;
  for (HMODULE m : mods) {
    if (modNameMatch(h, m, name))
      return static_cast<duint>(reinterpret_cast<uintptr_t>(m));
  }
  return 0;
}

bool NlResolveModuleExport(const char* atom, duint* out) {
  if (!atom || !*atom || !out) return false;
  *out = 0;
  HANDLE h = debugProcess();
  if (!h) return false;

  // Accept module!export or module.export (not path-like)
  char mod[256] = {};
  char exp[256] = {};
  const char* bang = strchr(atom, '!');
  const char* sep = bang;
  if (!sep) {
    // kernel32.GetProcAddress — last dot splits (skip if looks like .dll only)
    const char* lastDot = strrchr(atom, '.');
    if (!lastDot || lastDot == atom) return false;
    // reject pure "foo.dll"
    if (_stricmp(lastDot, ".dll") == 0 || _stricmp(lastDot, ".exe") == 0) return false;
    sep = lastDot;
  }
  const size_t modLen = static_cast<size_t>(sep - atom);
  if (modLen == 0 || modLen >= sizeof(mod)) return false;
  memcpy(mod, atom, modLen);
  mod[modLen] = '\0';
  strncpy_s(exp, sep + 1, _TRUNCATE);
  if (!exp[0]) return false;

  const duint base = NlModBaseFromName(mod);
  if (!base) return false;

  // Walk remote export table
  IMAGE_DOS_HEADER dos{};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base), &dos, sizeof(dos), &got) ||
      dos.e_magic != IMAGE_DOS_SIGNATURE)
    return false;
  IMAGE_NT_HEADERS64 nt{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dos.e_lfanew), &nt, sizeof(nt), &got))
    return false;
  if (nt.Signature != IMAGE_NT_SIGNATURE) return false;

  const auto& dir = nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
  if (dir.VirtualAddress == 0 || dir.Size == 0) return false;

  IMAGE_EXPORT_DIRECTORY expDir{};
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + dir.VirtualAddress), &expDir, sizeof(expDir),
                      &got))
    return false;

  std::vector<DWORD> names(expDir.NumberOfNames);
  std::vector<WORD> ords(expDir.NumberOfNames);
  std::vector<DWORD> funcs(expDir.NumberOfFunctions);
  if (expDir.NumberOfNames == 0 || expDir.NumberOfFunctions == 0) return false;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + expDir.AddressOfNames), names.data(),
                      names.size() * sizeof(DWORD), &got))
    return false;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + expDir.AddressOfNameOrdinals), ords.data(),
                      ords.size() * sizeof(WORD), &got))
    return false;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + expDir.AddressOfFunctions), funcs.data(),
                      funcs.size() * sizeof(DWORD), &got))
    return false;

  for (DWORD i = 0; i < expDir.NumberOfNames; ++i) {
    char ename[256] = {};
    if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(base + names[i]), ename, sizeof(ename) - 1, &got))
      continue;
    if (_stricmp(ename, exp) != 0) continue;
    const WORD ord = ords[i];
    if (ord >= funcs.size()) return false;
    const DWORD rva = funcs[ord];
    if (rva == 0) return false;
    *out = base + rva;
    return true;
  }
  return false;
}
