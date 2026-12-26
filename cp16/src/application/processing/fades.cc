#include "processing/fades.h"

static volatile bool fade_processing = false;
static volatile bool is_fade_direction_down;
static volatile float fade_coef = 0.0f;

void FADES_CalcFadeStep()
{
	if (!fade_processing)
		return;

	if (is_fade_direction_down)
	{
		if (fade_coef > 0.02f)
			fade_coef = fade_coef - 0.02f;
		else
		{
			fade_coef = 0.0f;
			fade_processing = false;
		}
	}
	else
	{
		if (fade_coef < 0.98f)
			fade_coef = fade_coef + 0.02f;
		else
		{
			fade_coef = 1.0f;
			fade_processing = false;
		}
	}
}

void FADES_Out()
{
	fade_processing = false;
	is_fade_direction_down = true;
	fade_processing = fade_coef > 0.0f;
}

void FADES_In()
{
	fade_processing = false;
	is_fade_direction_down = false;
	fade_processing = true;
}

bool FADES_isComplete()
{
	return !fade_processing;
}

float FADES_GetCoefficient()
{
	return fade_coef;
}

