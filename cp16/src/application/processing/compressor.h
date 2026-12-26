#ifndef _PROCESSING_COMPRESSOR_H_
#define _PROCESSING_COMPRESSOR_H_

#include "appdefs.h"

void GATE_ChangePreset(void);
void GATE_SetParameter(uint32_t val);
float GATE_Out(float efxout);

void COMPRESSOR_SetControls(uint8_t sustain, uint8_t volume);
void COMPRESSOR_Reset();
void COMPRESSOR_Process(const float *input, float *output);

#endif /* _PROCESSING_COMPRESSOR_H_ */
