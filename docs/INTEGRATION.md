# Integrating WindowCommon

产品磨合账本（Novus×ForgeLab 统一壳）：见 [product-decision-ledger.md](product-decision-ledger.md)、[capability-ledger-A-novus.md](capability-ledger-A-novus.md)、[capability-ledger-B-forgelab.md](capability-ledger-B-forgelab.md)。**A/B 同级**；ForgeLab 不是后补仓。  
引擎对接准备（复用核心、碰/不碰、展开序）：[m0-engine-prep.md](m0-engine-prep.md)。  
换机编壳：[cross-machine-novuslab.md](cross-machine-novuslab.md) · `NovusLab/scripts/init-env.ps1` + `build.ps1`。

## Relative path

Keep repos as siblings:

```text
<root>/WindowCommon
<root>/ForgeLab
<root>/NovusDbg
```

CMake / scripts use `../WindowCommon` from a host folder one level deep, or `../../WindowCommon` from nested plugin folders.

## C API

```c
#include "WindowCommon/wc_pe.h"

WC_PeInfo info;
WC_PeStatus st = wc_pe_parse_file("app.exe", &info);
/* or */ wc_pe_parse_memory(buf, size, &info);
```

Define `WC_STATIC` when linking `wc_pe.c` / static lib into a plugin DLL.

## What we deliberately do not do

- Do not deep-walk Export/Import when RVA is outside the buffer/`SizeOfImage`.
- Host-specific UI stays in host plugins; core stays C and boring.
