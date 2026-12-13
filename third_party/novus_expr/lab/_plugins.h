#pragma once

// Minimal subset of NovusDbg _plugins.h for ExpressionFunctions / ExpressionParser.

#include "_global.h"

typedef enum {
  ValueTypeNumber,
  ValueTypeString,
  ValueTypeAny,
  ValueTypeOptionalNumber,
  ValueTypeOptionalString,
  ValueTypeOptionalAny,
} ValueType;

typedef struct {
  const char* ptr;
  bool isOwner;
} StringValue;

typedef struct {
  ValueType type;
  duint number;
  StringValue string;
} ExpressionValue;
