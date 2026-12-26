#include "../processing/compressor.h"

#include "log.h"
#include "exp.h"


using namespace vdt;

static inline float dB2rap(float dB)
{
	return fast_expf(dB * (2.302585093f / 20.0f));
}

namespace {
constexpr unsigned block = 16;
constexpr unsigned window = 512 / block;
constexpr float ratioSlope = 1.0f - 1.0f / 12.0f;
// 1 - exp(-16 / (48000 * 0.050)), applied once per block.
constexpr float release = 0.00664449f;

struct Curve {
	float thresholdDb;
	float outputDb;
};
Curve curves[2];
unsigned activeCurve;
float __CCM_BSS__ powers[window];
unsigned cursor;
float gain;
float gainDb;
}

void COMPRESSOR_SetControls(uint8_t sustain, uint8_t volume)
{
	// Preserve the original integer dB steps, automatic makeup and 0.05 trim.
	const int threshold = -int(sqrtf(sustain > 31 ? 31 : sustain) * (50.0f / sqrtf(31.0f)));
	const int level = (volume > 31 ? 31 : volume) * 20 / 31;
	// Publish both coefficients together to the higher-priority audio ISR.
	const unsigned next = __atomic_load_n(&activeCurve, __ATOMIC_RELAXED) ^ 1U;
	curves[next] = {float(threshold), level - threshold * ratioSlope};
	__atomic_store_n(&activeCurve, next, __ATOMIC_RELEASE);
}

void COMPRESSOR_Reset()
{
	for (float &p : powers) p = 0.0f;
	cursor = 0;
	gain = 1.0f;
	gainDb = 26.0206f; // unity before the 0.05 trim
}

void COMPRESSOR_Process(const float *input, float *output)
{
	const Curve curve = curves[__atomic_load_n(&activeCurve, __ATOMIC_ACQUIRE)];
	float energy = 0.0f;
	float peak = 0.0f;
	for (unsigned i = 0; i < block; ++i)
	{
		energy += input[i] * input[i];
		const float sample = fabsf(input[i]);
		if (sample > peak) peak = sample;
	}
	powers[cursor] = energy;
	cursor = (cursor + 1) % window;

	// Sum positive block energies afresh. A subtract/add RMS accumulator
	// can retain a DC error or go negative as a note decays.
	float sum = 0.0f;
	for (float p : powers) sum += p;
	const float power = sum / (block * window);
	const float inputDb = power > 1e-12f ? fast_logf(power) * (10.0f / 2.302585093f) : -120.0f;
	const float over = inputDb - curve.thresholdDb;
	const float target = curve.outputDb - (over > 0.0f ? over * ratioSlope : 0.0f);

	// Reduce gain within this block. Recover more slowly across zero crossings.
	gainDb += (target - gainDb) * (target < gainDb ? 1.0f : release);
	float next = 0.05f * dB2rap(gainDb);
	// A pick attack after silence can hit the full makeup gain before
	// the RMS window fills. Limit both ends of this block's gain ramp.
	if (peak * (gain > next ? gain : next) > 0.94f)
	{
		const float ceiling = 0.94f / peak;
		if (gain > ceiling) gain = ceiling;
		if (next > ceiling)
		{
			next = ceiling;
			gainDb = fast_logf(next / 0.05f) * (20.0f / 2.302585093f);
		}
	}
	const float delta = (next - gain) / block;
	for (unsigned i = 0; i < block; ++i)
	{
		gain += delta;
		output[i] = input[i] * gain;
	}
	gain = next;
}

//------------------------------------------------Gate-----------------------------------------------------
#define ENV_TR 0.0001f
#define CLOSED  1
#define OPENING 2
#define OPEN    3
#define CLOSING 4
float env = 0.0f;
float t_level;
float gate = 0.0f;
float a_rate;
float fs = 46875.0f;
float d_rate = 6.85959239e-05f;
float cut;
int state;
int hold_count = 0.0f;
int Pthreshold;
int Prange;
int Pattack;
int Pdecay;
int Phold;
void Gate_Change(int np, int value)
{
	a_rate = 1000.0f / ((float) fs);
	switch (np) {
	case 0:
		Pthreshold = value;
		t_level = dB2rap((float) Pthreshold);
		break;
	case 1:
		Pdecay = value;
		d_rate = 1000.0f / ((float) Pdecay * fs);
		break;
	}
}

void GATE_ChangePreset(void)
{
	env = 0.0f;
	gate = 0.0f;
	state = CLOSED;
	hold_count = 0;
	int presets[2] = { -50, 1 };
	for (int n = 0; n < 2; n++)
		Gate_Change(n, presets[n]);
}

float GATE_Out(float efxout)
{
	float sum;
	sum = fabsf(efxout);
	if (sum > env)
		env = sum;
	else
		env = 0.0f;  //sum * ENV_TR + env * (1.0f - ENV_TR);
	//------------------------------------------------------------------
	if (state == CLOSED) {
		if (env >= t_level)
			state = OPENING;
	} else {
		if (state == OPENING) {
			gate += a_rate;
			if (gate >= 1.0f) {
				gate = 1.0f;
				state = OPEN;
			}
		} else {
			if (state == OPEN) {
				if (env < t_level)
					state = CLOSING;
			} else {
				if (state == CLOSING) {
					gate -= d_rate;
					if (env >= t_level)
						state = OPENING;
					else {
						if (gate <= 0.0f) {
							gate = 0.0f;
							state = CLOSED;
						}
					}
				}
			}
		}
	}
	return gate;
}

void GATE_SetParameter(uint32_t val)
{
	uint32_t va = val >> 8;
	val &= 0xff;

	switch (val & 0xff) {
	case 0:
		Gate_Change(0, -((31 - va) * (70.0f / 31.0f) + 17.0f));
		break;
	case 1:
		Gate_Change(1, va * (1270.0f / 31.0f) + 100);
		break;
	}
}
