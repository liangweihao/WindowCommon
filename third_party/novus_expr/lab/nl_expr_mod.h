#pragma once

#include "_global.h"

/** Lab 模块原子（D64 ★A）：对齐 NovusDbg mod.* 薄集。 */
duint NlModMainBase();
duint NlModBaseFromAddr(duint addr);
duint NlModSizeFromAddr(duint addr);
duint NlModBaseFromName(const char* name);
/** D64 ★E：`module.export` / `module!export` → 地址；失败返回 false。 */
bool NlResolveModuleExport(const char* atom, duint* out);
