#include "nl_expr_dis.h"

#include "TitanEngine.h"
#include "zydis_wrapper.h"

namespace {

bool decodeAt(duint addr, Zydis* zy) {
  if (!zy || addr == 0) return false;
  PROCESS_INFORMATION* pi = TitanGetProcessInformation();
  if (!pi || !pi->hProcess) return false;
  unsigned char mem[MAX_DISASM_BUFFER] = {};
  SIZE_T got = 0;
  if (!MemoryReadSafe(pi->hProcess, reinterpret_cast<LPVOID>(addr), mem, sizeof(mem), &got) ||
      got == 0) {
    return false;
  }
  return zy->Disassemble(addr, mem, got);
}

}  // namespace

duint NlDisLen(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.Size();
}

duint NlDisIsCall(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.IsCall() ? 1 : 0;
}

duint NlDisIsBranch(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  const auto any = Zydis::BTCallSem | Zydis::BTJmp | Zydis::BTRetSem | Zydis::BTLoop;
  return zy.IsBranchType(any) ? 1 : 0;
}

duint NlDisIsRet(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.IsRet() ? 1 : 0;
}

duint NlDisIsJmp(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.IsJump() ? 1 : 0;
}

duint NlDisBranchDest(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return static_cast<duint>(zy.BranchDestination());
}

duint NlDisIsNop(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.IsNop() ? 1 : 0;
}

duint NlDisIsInt3(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.IsInt3() ? 1 : 0;
}

String NlDisMnemonic(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return {};
  String m = zy.Mnemonic();
  for (char& c : m) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  }
  return m;
}

duint NlDisOpCount(duint addr) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return 0;
  return zy.OpCount();
}

String NlDisOperand(duint addr, duint index) {
  Zydis zy;
  if (!decodeAt(addr, &zy) || !zy.Success()) return {};
  if (index >= zy.OpCount()) return {};
  return zy.OperandText(static_cast<uint8_t>(index));
}
