#pragma once
#include <stdint.h>

// Initially the UI loads clean. Only report stable changes to the physical
// switch, so a software-selected preset stays selected until the next edge.
class ChannelSwitch
{
	bool active = false;
	bool candidate = false;
	uint32_t since = 0;
public:
	bool changed(bool drive, uint32_t nowMs)
	{
		if (drive != candidate)
		{
			candidate = drive;
			since = nowMs;
		}
		if (candidate == active || nowMs - since < 6) return false;
		active = candidate;
		return true;
	}
};
