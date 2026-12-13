#pragma once

#include "_global.h"
#include "stringutils.h"

/** D83/D86/D88：薄 dis.*（Zydis；【NovusDbg】exprfunc 子集）。 */
duint NlDisLen(duint addr);
duint NlDisIsCall(duint addr);
duint NlDisIsBranch(duint addr);
duint NlDisIsRet(duint addr);
duint NlDisIsJmp(duint addr);
duint NlDisBranchDest(duint addr);
duint NlDisIsNop(duint addr);
duint NlDisIsInt3(duint addr);
/** 助记符小写；失败返回空串（调用方 BridgeAlloc）。 */
String NlDisMnemonic(duint addr);
duint NlDisOpCount(duint addr);
String NlDisOperand(duint addr, duint index);
