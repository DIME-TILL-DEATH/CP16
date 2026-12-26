// Run from repository root with g++ -O2 -Icp16/src/include tests/compressor.cc -o /tmp/cm && /tmp/cm
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdint>
#define _PROCESSING_COMPRESSOR_H_
#define __CCM_BSS__
#ifdef LEGACY
void COMPRESSOR_SetParameter(uint32_t);
#endif
#include "../cp16/src/application/processing/compressor.cc"

static void configure(unsigned s, unsigned v)
{
#ifdef LEGACY
	COMPRESSOR_Init();
	COMPRESSOR_ChangePreset(0, 0);
	COMPRESSOR_SetParameter(s << 8);
	COMPRESSOR_SetParameter(2 | (v << 8));
#else
	COMPRESSOR_Reset();
	COMPRESSOR_SetControls(s, v);
#endif
}

static void process(float *data)
{
#ifdef LEGACY
	for (int i = 0; i < 16; ++i) data[i] = COMPRESSOR_Out(data[i]);
#else
	COMPRESSOR_Process(data, data);
#endif
}

int main()
{
	float data[16];
	configure(19, 4);
	double minimum = 1e6, maximum = 0;
	for (int n = 0; n < 96000; n += 16)
	{
		float ref[16];
		for (int i = 0; i < 16; ++i)
			data[i] = ref[i] = 0.1 * sin(2 * M_PI * 82.4 * (n + i) / 48000.);
		process(data);
		for (int i = 0; i < 16; ++i)
		{
			assert(std::isfinite(data[i]));
			if (n < 48000 || std::abs(ref[i]) < 0.001) continue;
			double g = data[i] / ref[i];
			minimum = std::fmin(g, minimum);
			maximum = std::fmax(g, maximum);
		}
	}
	printf("82.4 Hz gain ripple %.4f dB\n", 20 * log10(maximum / minimum));
#ifndef LEGACY
	assert(20 * log10(maximum / minimum) < 0.1);
	for (int s = 0; s <= 31; ++s)
	for (int v = 0; v <= 31; ++v)
	{
		configure(s, v);
		for (int k = 0; k < 1500; ++k)
		{
			for (float &x : data) x = 0.1f;
			process(data);
		}
		const int threshold = -int(sqrtf(s) * (50.0f / sqrtf(31.0f)));
		const double expected = v * 20 / 31 - std::fmax(threshold, -20.0) * 11 / 12;
		assert(std::abs(20 * log10(data[15] / 0.005) - expected) < 0.01);
		for (int k = 0; k < 64; ++k)
		{
			for (float &x : data) x = 0;
			process(data);
			for (float x : data) assert(x == 0);
		}
	}
	puts("1024 control pairs + silence OK");
	configure(31, 31);
	for (int k = 0; k < 6000; ++k)
	{
		for (float &x : data) x = 0;
		process(data);
	}
	for (int k = 0; k < 3000; ++k)
	{
		for (int i = 0; i < 16; ++i)
			data[i] = 0.25 * cos(2 * M_PI * 82.4 * (16 * k + i) / 48000.);
		process(data);
		for (float x : data) assert(std::abs(x) <= 0.94001f);
	}
	puts("Attack after silence OK");
#endif
}
