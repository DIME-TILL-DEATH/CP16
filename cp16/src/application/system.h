#ifndef _SYSTEM_H_
#define _SYSTEM_H_

#include "appdefs.h"

enum {
	PHONES = 0, LINE, BALANCE, MONITOR
};

#define FIRMWARE_STRING_SIZE 20
typedef struct {
	uint8_t empty[2];
	uint8_t output_mode;
	uint8_t reserved[8];
	uint8_t eol_symb = '\n';
	char firmware_version[FIRMWARE_STRING_SIZE];
#ifdef __LA3_MOD__
	uint8_t la3_cln_preset;
	uint8_t la3_drv_preset;
#endif
} system_parameters_t;

extern system_parameters_t system_parameters;

extern uint8_t bank_pres[];

enum bank_pres_field_t {
	bpf_bank = 0, bpf_preset = 1
};

inline auto decode_preset(const uint32_t val)
{
	struct bank_preset_t {
		uint8_t bank;
		uint8_t preset;
	} bp = { (val >> 4) & 0xf, val & 0xf };
	return bp;
}

inline void decode_preset(uint8_t *bp, const uint32_t val)
{
	auto [bank, preset] = decode_preset(val);
	bp[bpf_bank] = bank;
	bp[bpf_preset] = preset;
}


#endif /* _SYSTEM_H_ */
