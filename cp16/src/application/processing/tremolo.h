#ifndef _PROCESSING_TREMOLO_H_
#define _PROCESSING_TREMOLO_H_

#include "preset.h"

typedef enum
{
	TREMOLO_DEPTH,
	TREMOLO_RATE,
	TREMOLO_FORM

}TREMOLO_param_type_t;

void TREMOLO_Step(void);
void TREMOLO_SetParameters(TREMOLO_param_type_t param_type, uint32_t val);
float TREMOLO_GetVolume(void);


#endif /* _PROCESSING_TREMOLO_H_ */
