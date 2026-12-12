// D44: link-only smoke — proves vendor TitanEngine + zydis_wrapper compile.
// No NovusLab UI / session wiring.

#include "TitanEngine.h"
#include "zydis_wrapper.h"

#include <cstdio>

int main() {
  // Touch exported symbols so the linker must resolve them.
  volatile auto attach = &AttachDebugger;
  volatile auto detach = &DetachDebuggerEx;
  volatile auto stop = &StopDebug;
  (void)attach;
  (void)detach;
  (void)stop;

  Zydis zy;
  const unsigned char nop[] = {0x90};
  const bool ok = zy.Disassemble(/*addr*/ 0, nop, sizeof(nop));
  std::printf("nl_engine_smoke: zydis_nop=%d attach=%p\n", ok ? 1 : 0,
              reinterpret_cast<const void*>(attach));
  return 0;
}
