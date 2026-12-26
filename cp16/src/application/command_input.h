#pragma once
#include "console.h"

// Both USB CDC and UART deliver bytes through this queue. Limit the idle
// time per byte without imposing a total transfer time on a slow UART.
namespace CommandInput {
inline bool byte(char &c)
{
	return ConsoleTask->ReadFromInputBuff(&c, pdMS_TO_TICKS(3000)) == TQueue::qrrPass;
}

inline bool bytes(char *out, unsigned count)
{
	for (unsigned i = 0; i < count; ++i)
		if (!byte(out[i])) return false;
	return true;
}

template<unsigned N>
bool line(char (&out)[N])
{
	unsigned used = 0;
	char c;
	bool valid = true;
	while (byte(c))
	{
		if (c == '\n' || c == '\r')
		{
			out[used] = 0;
			return valid;
		}
		if (!c || used == N - 1) valid = false;
		else out[used++] = c;
	}
	return false;
}

inline bool size(const char *text, unsigned limit, unsigned &result)
{
	if (!text || !*text) return false;
	unsigned n = 0;
	while (*text)
	{
		const unsigned digit = *text++ - '0';
		if (digit > 9 || n > limit / 10 || (n == limit / 10 && digit > limit % 10))
			return false;
		n = n * 10 + digit;
	}
	result = n;
	return true;
}
}
