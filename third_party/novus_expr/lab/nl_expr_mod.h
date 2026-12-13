#pragma once

#include "_global.h"
#include "stringutils.h"

/** Lab 模块原子（D64 ★A）：对齐 NovusDbg mod.* 薄集。 */
duint NlModMainBase();
duint NlModBaseFromAddr(duint addr);
duint NlModSizeFromAddr(duint addr);
duint NlModBaseFromName(const char* name);
/** D64 ★E：`module.export` / `module!export` → 地址；失败返回 false。 */
bool NlResolveModuleExport(const char* atom, duint* out);
/** D82 ★A：地址是否可读（VirtualQueryEx）；可读返回 1。 */
duint NlMemValid(duint addr);
/** D87 ★A：按宽度读内存（失败返回 0；对齐 NovusDbg mem.* 薄集）。 */
duint NlMemByte(duint addr);
duint NlMemWord(duint addr);
duint NlMemDword(duint addr);
duint NlMemQword(duint addr);
/** D90 ★A：读 C 串 / UTF-16LE→UTF-8；maxlen 字符上限（0=默认 256）。 */
String NlMemReadString(duint addr, duint maxLen);
String NlMemUtf16(duint addr, duint maxChars);
/** D92 ★B：写 C 串 / UTF-16LE（含 NUL）；成功返回 1。 */
duint NlMemWriteString(duint addr, const char* utf8);
duint NlMemWriteUtf16(duint addr, const char* utf8);
/** D97 ★A：按宽写数值（小端）；成功返回 1。 */
duint NlMemWriteByte(duint addr, duint value);
duint NlMemWriteWord(duint addr, duint value);
duint NlMemWriteDword(duint addr, duint value);
duint NlMemWriteQword(duint addr, duint value);
/** D94 ★B：dbghelp SymFromAddr；无符号返回空串。 */
String NlSymName(duint addr);
/** D98 ★A：dbghelp SymFromName；失败返回 0。 */
duint NlSymFromName(const char* name);
