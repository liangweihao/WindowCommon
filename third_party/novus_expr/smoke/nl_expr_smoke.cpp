#include "nl_break_condition.h"

#include <cstdio>

int main() {
  NlExprInit();
  const struct {
    const char* expr;
    char expect;  // -2 = only check not -1 for truthy path; else exact
  } cases[] = {
      {"0", 0},
      {"1", 1},
      {"1+1", 1},
      {"2-2", 0},
      {"3==3", 1},
      {"3==4", 0},
      {"1&&0", 0},
      {"1||0", 1},
      {"0x10==16", 1},
      {"true", 1},
      {"false", 0},
  };
  int fail = 0;
  for (const auto& c : cases) {
    const char got = NlGetConditionValue(c.expr);
    if (got != c.expect) {
      std::printf("FAIL '%s' got=%d expect=%d\n", c.expr, static_cast<int>(got),
                  static_cast<int>(c.expect));
      ++fail;
    } else {
      std::printf("OK   '%s' -> %d\n", c.expr, static_cast<int>(got));
    }
  }
  const char bad = NlGetConditionValue("this_is_not_a_thing");
  if (bad != -1) {
    std::printf("FAIL unknown atom should be -1 got=%d\n", static_cast<int>(bad));
    ++fail;
  } else {
    std::printf("OK   unknown -> -1\n");
  }
  return fail ? 1 : 0;
}
