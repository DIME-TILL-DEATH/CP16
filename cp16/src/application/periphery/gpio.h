#ifndef __GPIO_H__
#define __GPIO_H__

#include "appdefs.h"

void GPIO_Init();
void EXTI_Init();
extern volatile bool controlsReady;

void GPIO_SetTestPin();
void GPIO_ResetTestPin();

#endif /*__GPIO_H__*/
