#pragma once

/**
 * D57 ★C：【NovusDbg】breakCondition 语义（getConditionValue）。
 * 求值走 vendor ExpressionParser + Lab Titan 原子（寄存器/内存/数/变量）。
 *
 * @return 1 = 真（应停）, 0 = 假（续跑）, -1 = 求值错误（宿主强制停）
 */
#ifdef __cplusplus
extern "C" {
#endif

void NlExprInit(void);

/** 空串 / nullptr → -1（调用方应对「无条件」自行当 1）。 */
char NlGetConditionValue(const char* expression);

#ifdef __cplusplus
}
#endif
