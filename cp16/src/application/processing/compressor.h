#ifndef _PROCESSING_COMPRESSOR_H_
#define _PROCESSING_COMPRESSOR_H_

#include "appdefs.h"

void GATE_ChangePreset(void);
void GATE_Reset();
void GATE_SetParameter(uint32_t val);
float GATE_Out(float efxout);

void COMPRESSOR_ChangePreset(int dgui, int npreset);
void COMPRESSOR_Init(void);
void COMPRESSOR_SetParameter(uint32_t val);
float COMPRESSOR_Out(float efxout);

#endif /* _PROCESSING_COMPRESSOR_H_ */
