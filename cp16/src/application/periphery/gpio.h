#ifndef __GPIO_H__
#define __GPIO_H__

#include "appdefs.h"

void GPIO_Init();
void EXTI_Init();

#ifdef CP16_PB7_TIMING
void GPIO_SetTestPin();
void GPIO_ResetTestPin();
#else
inline void GPIO_SetTestPin() {}
inline void GPIO_ResetTestPin() {}
#endif

#endif /*__GPIO_H__*/
