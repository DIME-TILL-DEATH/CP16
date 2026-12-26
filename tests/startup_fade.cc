// g++ -Icp16/src/application tests/startup_fade.cc -o /tmp/fade && /tmp/fade
#include <cassert>
#include "processing/fades.cc"

void finish(float value)
{
	for (int i = 0; i < 55; ++i)
	{
		FADES_CalcFadeStep();
		assert(FADES_GetCoefficient() >= 0 && FADES_GetCoefficient() <= 1);
	}
	assert(FADES_isComplete() && FADES_GetCoefficient() == value);
}

int main()
{
	FADES_Out();
	assert(FADES_isComplete() && FADES_GetCoefficient() == 0);
	FADES_In();
	finish(1);
	for (int n = 0; n < 55; ++n)
	{
		FADES_Out();
		finish(0);
		FADES_In();
		for (int i = 0; i < n; ++i) FADES_CalcFadeStep();
		FADES_Out();
		finish(0);
		FADES_In();
		finish(1);
	}
}
