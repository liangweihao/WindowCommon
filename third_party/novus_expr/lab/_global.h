#pragma once

// Lab-local stand-in for NovusDbg dbg/_global.h — only what expressionparser needs.

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <Windows.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN64
typedef unsigned long long duint;
typedef signed long long dsint;
#define ArchValue(x32value, x64value) (x64value)
#else
typedef unsigned long duint;
typedef signed long dsint;
#define ArchValue(x32value, x64value) (x32value)
#endif

typedef short int16;
typedef unsigned short uint16;
typedef int int32;
typedef unsigned int uint32;
typedef long long int64;
typedef unsigned long long uint64;
typedef unsigned char byte_t;

#ifndef QT_TRANSLATE_NOOP
#define QT_TRANSLATE_NOOP(context, source) source
#endif

#ifndef _In_z_
#define _In_z_
#endif
#ifndef _Printf_format_string_
#define _Printf_format_string_
#endif

#include "stringutils.h"

// Bridge/GUI stubs so vendor ExpressionParser links without x64dbg bridge.
inline const char* GuiTranslateText(const char* source) { return source ? source : ""; }
inline void* BridgeAlloc(size_t size) { return size ? malloc(size) : nullptr; }
inline void BridgeFree(void* ptr) { free(ptr); }
