#include "value.h"

#include "console.h"
#include "expressionparser.h"
#include "nl_expr_mod.h"
#include "variable.h"

#include "TitanEngine.h"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>

namespace {
bool g_signedCalc = false;

bool ieq(const char* a, const char* b) { return a && b && _stricmp(a, b) == 0; }

bool isDecNumber(const char* s) {
  if (!s || !*s) return false;
  if (*s == '.') return false;
  char* end = nullptr;
  errno = 0;
  (void)strtoull(s, &end, 10);
  return end && *end == '\0' && errno == 0 && end != s;
}

bool isHexNumber(const char* s) {
  if (!s || !*s) return false;
  if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
  else if (s[0] == 'x' || s[0] == 'X') s += 1;
  if (!*s) return false;
  for (const char* p = s; *p; ++p) {
    if (!std::isxdigit(static_cast<unsigned char>(*p))) return false;
  }
  return true;
}

HANDLE activeThread() {
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  return pi ? pi->hThread : nullptr;
}

HANDLE activeProcess() {
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  return pi ? pi->hProcess : nullptr;
}

struct RegMap {
  const char* name;
  TitanRegister reg;
  int size;  // bytes of logical width for UI; Titan still returns ULONG_PTR
};

// Common GP + flags used in breakCondition.
const RegMap kRegs[] = {
#ifdef _WIN64
    {"rax", UE_RAX, 8}, {"rbx", UE_RBX, 8}, {"rcx", UE_RCX, 8}, {"rdx", UE_RDX, 8},
    {"rsi", UE_RSI, 8}, {"rdi", UE_RDI, 8}, {"rbp", UE_RBP, 8}, {"rsp", UE_RSP, 8},
    {"rip", UE_RIP, 8}, {"r8", UE_R8, 8},   {"r9", UE_R9, 8},   {"r10", UE_R10, 8},
    {"r11", UE_R11, 8}, {"r12", UE_R12, 8}, {"r13", UE_R13, 8}, {"r14", UE_R14, 8},
    {"r15", UE_R15, 8}, {"rflags", UE_RFLAGS, 8}, {"eflags", UE_RFLAGS, 8},
#endif
    {"eax", UE_EAX, 4}, {"ebx", UE_EBX, 4}, {"ecx", UE_ECX, 4}, {"edx", UE_EDX, 4},
    {"esi", UE_ESI, 4}, {"edi", UE_EDI, 4}, {"ebp", UE_EBP, 4}, {"esp", UE_ESP, 4},
    {"eip", UE_EIP, 4}, {"cip", UE_CIP, sizeof(duint)}, {"csp", UE_CSP, sizeof(duint)},
};

bool lookupRegister(const char* name, duint* out, int* size) {
  if (!name || !out) return false;
  HANDLE th = activeThread();
  if (!th) return false;
  for (const auto& r : kRegs) {
    if (ieq(name, r.name)) {
      *out = static_cast<duint>(GetContextDataEx(th, r.reg));
      if (size) *size = r.size;
      return true;
    }
  }
  // flags: zf/cf/... as single bits from RFLAGS/EFLAGS
  const duint flags = static_cast<duint>(GetContextDataEx(th, UE_CFLAGS));
  struct FlagBit {
    const char* n;
    duint bit;
  };
  const FlagBit flagsBits[] = {
      {"cf", 0}, {"pf", 2}, {"af", 4}, {"zf", 6}, {"sf", 7}, {"tf", 8},
      {"if", 9}, {"df", 10}, {"of", 11},
  };
  for (const auto& f : flagsBits) {
    if (ieq(name, f.n)) {
      *out = (flags >> f.bit) & 1;
      if (size) *size = 1;
      return true;
    }
  }
  return false;
}

bool parseMemoryAtom(const char* string, duint* value, int* value_size, bool silent) {
  // Forms: [expr] | n:[expr] | byte:[expr] | word:[expr] | dword:[expr] | qword:[expr]
  if (!string || !value) return false;
  const char* p = string;
  int readSize = static_cast<int>(sizeof(duint));
  if (_strnicmp(p, "byte:", 5) == 0) {
    readSize = 1;
    p += 5;
  } else if (_strnicmp(p, "word:", 5) == 0) {
    readSize = 2;
    p += 5;
  } else if (_strnicmp(p, "dword:", 6) == 0) {
    readSize = 4;
    p += 6;
  } else if (_strnicmp(p, "qword:", 6) == 0) {
    readSize = 8;
    p += 6;
  } else if (std::isdigit(static_cast<unsigned char>(p[0])) && p[1] == ':' && p[2] == '[') {
    readSize = p[0] - '0';
    if (readSize < 1 || readSize > static_cast<int>(sizeof(duint))) readSize = sizeof(duint);
    p += 2;
  }
  if (*p != '[') return false;
  const char* close = strrchr(p, ']');
  if (!close || close <= p + 1) return false;

  String inner(p + 1, static_cast<size_t>(close - (p + 1)));
  duint addr = 0;
  if (!valfromstring(inner.c_str(), &addr, silent, false, nullptr, nullptr, nullptr, false)) {
    if (!silent) dprintf("novus_expr: bad mem addr expr '%s'\n", inner.c_str());
    return false;
  }

  HANDLE hp = activeProcess();
  if (!hp) {
    *value = 0;
    if (value_size) *value_size = 0;
    return true;
  }

  unsigned char buf[8] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(hp, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(addr)), buf,
                      static_cast<SIZE_T>(readSize), &got) ||
      got == 0) {
    if (!silent) dprintf("novus_expr: MemoryReadSafe fail @ 0x%llX\n", static_cast<unsigned long long>(addr));
    return false;
  }
  duint result = 0;
  memcpy(&result, buf, static_cast<size_t>(got < sizeof(duint) ? got : sizeof(duint)));
  *value = result;
  if (value_size) *value_size = static_cast<int>(got);
  return true;
}
}  // namespace

bool valuesignedcalc() { return g_signedCalc; }
void valuesetsignedcalc(bool a) { g_signedCalc = a; }

bool convertLongLongNumber(const char* str, unsigned long long& result, int radix) {
  if (!str) return false;
  errno = 0;
  char* end = nullptr;
  result = strtoull(str, &end, radix);
  if (!result && end == str) return false;
  if (result == ULLONG_MAX && errno) return false;
  if (!end || *end) return false;
  return true;
}

bool convertNumber(const char* str, duint& result, int radix) {
  unsigned long long llr = 0;
  if (!convertLongLongNumber(str, llr, radix)) return false;
  result = static_cast<duint>(llr);
  return true;
}

int valfromstring_noexpr_isvar(const char* string) {
  if (!string || !*string) return 0;
  if (isDecNumber(string)) return 1;
  if (isHexNumber(string)) return 2;
  return 0;
}

bool valfromstring_noexpr(const char* string, duint* value, bool silent, bool /*baseonly*/,
                          int* value_size, bool* isvar, bool* hexonly) {
  if (!value || !string || !*string) return false;
  if (hexonly) *hexonly = false;

  switch (valfromstring_noexpr_isvar(string)) {
    case 1:
      if (value_size) *value_size = 0;
      if (isvar) *isvar = false;
      return convertNumber(string[0] == '.' ? string + 1 : string, *value, 10);
    case 2: {
      if (value_size) *value_size = 0;
      if (isvar) *isvar = false;
      const char* s = string;
      if (*s == 'x' || *s == 'X') ++s;
      else if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
      return convertNumber(s, *value, 16);
    }
    default:
      if (isvar) *isvar = true;
      break;
  }

  // Memory atom (may contain nested expression inside [])
  if (string[0] == '[' || strstr(string, ":[") || _strnicmp(string, "byte:", 5) == 0 ||
      _strnicmp(string, "word:", 5) == 0 || _strnicmp(string, "dword:", 6) == 0 ||
      _strnicmp(string, "qword:", 6) == 0) {
    return parseMemoryAtom(string, value, value_size, silent);
  }

  int regSize = 0;
  if (lookupRegister(string, value, &regSize)) {
    if (value_size) *value_size = regSize;
    if (hexonly) *hexonly = true;
    return true;
  }

  duint varVal = 0;
  if (varget(string, &varVal, nullptr, nullptr)) {
    *value = varVal;
    if (value_size) *value_size = sizeof(duint);
    return true;
  }

  // D64 ★E：module.export / module!export
  if (NlResolveModuleExport(string, value)) {
    if (value_size) *value_size = sizeof(duint);
    if (hexonly) *hexonly = true;
    return true;
  }

  if (!silent) dprintf("novus_expr: unknown atom '%s'\n", string);
  return false;
}

bool valfromstring(const char* string, duint* value, bool silent, bool baseonly, int* value_size,
                   bool* isvar, bool* hexonly, bool allowassign) {
  if (!value || !string) return false;
  if (!*string) {
    *value = 0;
    return true;
  }
  ExpressionParser parser(string);
  duint result = 0;
  if (!parser.Calculate(result, valuesignedcalc(), allowassign, silent, baseonly, value_size, isvar,
                        hexonly))
    return false;
  *value = result;
  return true;
}

bool valrequiresbuffer(const char* /*string*/) { return false; }

bool valsetbuffer(const char* /*string*/, const void* /*data*/, size_t /*size*/, bool /*silent*/) {
  return false;
}

bool valsetscalar(const char* string, duint value, bool /*silent*/) {
  if (!string) return false;
  return varset(string, value, false);
}

bool setregister(const char* /*string*/, duint /*value*/) { return false; }
bool setflag(const char* /*string*/, bool /*set*/) { return false; }

duint getregister(int* size, const char* string) {
  duint v = 0;
  int sz = 0;
  if (!lookupRegister(string, &v, &sz)) return 0;
  if (size) *size = sz;
  return v;
}
