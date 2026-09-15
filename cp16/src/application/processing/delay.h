#ifndef _PROCESSING_DELAY_H_
#define _PROCESSING_DELAY_H_

#include "preset.h"

typedef enum
{
	DELAY_MIX,
	DELAY_TIME,
	DELAY_FEEDBACK,
	DELAY_HPF,
	DELAY_LPF
}DELAY_param_type_t;

void DELAY_Init();
void DELAY_Process(float* inl , float* inr, float* outl, float* outr);
void DELAY_SetParameters(DELAY_param_type_t param_type, uint32_t val);
void DELAY_MemClear();

#endif /* _PROCESSING_DELAY_H_ */
