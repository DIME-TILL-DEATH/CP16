#include "processing/fades.h"

bool fade_processing = false;
bool is_fade_direction_down;
float fade_coef = 1.0f;

void FADES_CalcFadeStep()
{
	if (!fade_processing)
		return;

	if (is_fade_direction_down)
	{
		if(fade_coef > 0.0f)
		{
			fade_coef -= 0.02f;
		}
		else
		{
			fade_coef = 0.0f;
			fade_processing = false;
		}
	}
	else
	{
		if(fade_coef < 1.0f)
		{
			fade_coef += 0.02f;
		}
		else
		{
			fade_coef = 1.0f;
			fade_processing = false;
		}
	}
}

void FADES_Out()
{
	fade_processing = true;
	is_fade_direction_down = true;
}

void FADES_In()
{
	fade_processing = true;
	is_fade_direction_down = false;
}

bool FADES_isComplete()
{
	return !fade_processing;
}

float FADES_GetCoefficient()
{
	return fade_coef;
}

