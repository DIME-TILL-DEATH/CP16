#ifndef _PROCESSING_CHORUS_H_
#define _PROCESSING_CHORUS_H_


#include "preset.h"

typedef enum
{
	CHORUS_MIX,
	CHORUS_RATE,
	CHORUS_WIDTH,
	CHORUS_HPF
}CHORUS_param_type_t;

void CHORUS_Process(float* in, float* out);
void CHORUS_SetParameters(CHORUS_param_type_t param_type, uint32_t val);

#endif /* _PROCESSING_CHORUS_H_ */
