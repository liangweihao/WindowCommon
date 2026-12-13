#include "nl_expr_mod.h"

#include "TitanEngine.h"

#include <DbgHelp.h>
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

duint NlMemValid(duint addr) {
  HANDLE h = debugProcess();
  if (!h || addr == 0) return 0;
  MEMORY_BASIC_INFORMATION mbi{};
  if (VirtualQueryEx(h, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == 0) return 0;
  if (mbi.State != MEM_COMMIT) return 0;
  const DWORD p = mbi.Protect & 0xFF;
  switch (p) {
    case PAGE_READONLY:
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
      return 1;
    default:
      return 0;
  }
}

namespace {

duint memReadWidth(duint addr, size_t nbytes) {
  HANDLE h = debugProcess();
  if (!h || addr == 0 || nbytes == 0 || nbytes > sizeof(duint)) return 0;
  unsigned char buf[8] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), buf, nbytes, &got) || got < nbytes) return 0;
  duint result = 0;
  std::memcpy(&result, buf, nbytes);
  return result;
}

}  // namespace

duint NlMemByte(duint addr) { return memReadWidth(addr, 1); }
duint NlMemWord(duint addr) { return memReadWidth(addr, 2); }
duint NlMemDword(duint addr) { return memReadWidth(addr, 4); }
duint NlMemQword(duint addr) {
#if defined(_WIN64)
  return memReadWidth(addr, 8);
#else
  return memReadWidth(addr, 4);
#endif
}

namespace {

duint memWriteWidth(duint addr, duint value, size_t nbytes) {
  HANDLE h = debugProcess();
  if (!h || addr == 0 || nbytes == 0 || nbytes > sizeof(duint)) return 0;
  unsigned char buf[8] = {};
  for (size_t i = 0; i < nbytes; ++i) {
    buf[i] = static_cast<unsigned char>((value >> (8 * i)) & 0xFFu);
  }
  SIZE_T written = 0;
  if (!MemoryWriteSafe(h, reinterpret_cast<LPVOID>(addr), buf, nbytes, &written) ||
      written != nbytes) {
    return 0;
  }
  return 1;
}

}  // namespace

duint NlMemWriteByte(duint addr, duint value) { return memWriteWidth(addr, value, 1); }
duint NlMemWriteWord(duint addr, duint value) { return memWriteWidth(addr, value, 2); }
duint NlMemWriteDword(duint addr, duint value) { return memWriteWidth(addr, value, 4); }
duint NlMemWriteQword(duint addr, duint value) {
#if defined(_WIN64)
  return memWriteWidth(addr, value, 8);
#else
  return memWriteWidth(addr, value, 4);
#endif
}

String NlMemReadString(duint addr, duint maxLen) {
  HANDLE h = debugProcess();
  if (!h || addr == 0) return {};
  if (maxLen == 0 || maxLen > 4096) maxLen = 256;
  String out;
  out.reserve(static_cast<size_t>(maxLen));
  for (duint i = 0; i < maxLen; ++i) {
    unsigned char b = 0;
    SIZE_T got = 0;
    if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr + i), &b, 1, &got) || got != 1) break;
    if (b == 0) break;
    if (b < 32 || b > 126) {
      out.push_back('.');
    } else {
      out.push_back(static_cast<char>(b));
    }
  }
  return out;
}

String NlSymName(duint addr) {
  HANDLE h = debugProcess();
  if (!h || addr == 0) return {};
  if (!SymInitialize(h, nullptr, TRUE)) return {};
  char nameBuf[sizeof(SYMBOL_INFO) + 512] = {};
  auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
  sym->SizeOfStruct = sizeof(SYMBOL_INFO);
  sym->MaxNameLen = 511;
  DWORD64 disp = 0;
  String out;
  if (SymFromAddr(h, addr, &disp, sym) && sym->Name[0] != '\0') {
    out = sym->Name;
  }
  SymCleanup(h);
  return out;
}

duint NlSymFromName(const char* name) {
  HANDLE h = debugProcess();
  if (!h || !name || name[0] == '\0') return 0;
  if (!SymInitialize(h, nullptr, TRUE)) return 0;
  char nameBuf[sizeof(SYMBOL_INFO) + 512] = {};
  auto* sym = reinterpret_cast<SYMBOL_INFO*>(nameBuf);
  sym->SizeOfStruct = sizeof(SYMBOL_INFO);
  sym->MaxNameLen = 511;
  duint out = 0;
  if (SymFromName(h, name, sym) && sym->Address != 0) {
    out = static_cast<duint>(sym->Address);
  }
  SymCleanup(h);
  return out;
}

duint NlMemWriteString(duint addr, const char* utf8) {
  HANDLE h = debugProcess();
  if (!h || addr == 0 || !utf8) return 0;
  const size_t n = std::strlen(utf8);
  if (n > 4095) return 0;
  SIZE_T written = 0;
  if (!MemoryWriteSafe(h, reinterpret_cast<LPVOID>(addr), utf8, n + 1, &written) ||
      written < n + 1) {
    return 0;
  }
  return 1;
}

duint NlMemWriteUtf16(duint addr, const char* utf8) {
  HANDLE h = debugProcess();
  if (!h || addr == 0 || !utf8) return 0;
  const int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, nullptr, 0);
  if (wlen <= 0 || wlen > 2048) return 0;
  std::vector<wchar_t> wbuf(static_cast<size_t>(wlen), 0);
  if (MultiByteToWideChar(CP_UTF8, 0, utf8, -1, wbuf.data(), wlen) <= 0) return 0;
  SIZE_T written = 0;
  const SIZE_T bytes = static_cast<SIZE_T>(wlen) * sizeof(wchar_t);
  if (!MemoryWriteSafe(h, reinterpret_cast<LPVOID>(addr), wbuf.data(), bytes, &written) ||
      written < bytes) {
    return 0;
  }
  return 1;
}

String NlMemUtf16(duint addr, duint maxChars) {
  HANDLE h = debugProcess();
  if (!h || addr == 0) return {};
  if (maxChars == 0 || maxChars > 2048) maxChars = 256;
  std::vector<wchar_t> wbuf(static_cast<size_t>(maxChars) + 1, 0);
  SIZE_T got = 0;
  const SIZE_T want = static_cast<SIZE_T>(maxChars) * sizeof(wchar_t);
  if (!MemoryReadSafe(h, reinterpret_cast<LPVOID>(addr), wbuf.data(), want, &got) || got < 2) {
    return {};
  }
  const size_t nChars = got / sizeof(wchar_t);
  size_t len = 0;
  for (; len < nChars; ++len) {
    if (wbuf[len] == 0) break;
  }
  if (len == 0) return {};
  const int need = WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), static_cast<int>(len), nullptr, 0,
                                       nullptr, nullptr);
  if (need <= 0) return {};
  String out(static_cast<size_t>(need), '\0');
  WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), static_cast<int>(len), out.data(), need, nullptr,
                      nullptr);
  return out;
}
