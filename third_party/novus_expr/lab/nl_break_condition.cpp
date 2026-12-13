#include "nl_break_condition.h"

#include "expressionfunctions.h"
#include "value.h"
#include "variable.h"

#include <cstdint>

void NlExprInit(void) {
  varinit();
  ExpressionFunctions::Init();
}

char NlGetConditionValue(const char* expression) {
  if (!expression) return -1;
  // Match NovusDbg debugger.cpp getConditionValue short-circuit.
  const auto word = *reinterpret_cast<const uint16_t*>(expression);
  if (word == static_cast<uint16_t>('0')) return 0;
  if (word == static_cast<uint16_t>('1')) return 1;
  if (!*expression) return -1;

  duint value = 0;
  if (valfromstring(expression, &value, /*silent=*/true, /*baseonly=*/false, nullptr, nullptr,
                    nullptr, /*allowassign=*/false))
    return value != 0 ? 1 : 0;
  return -1;
}
