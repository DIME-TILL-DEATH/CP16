#include "console_handlers.h"
#include "comm_handlers_legacy.h"

#include "math.h"

#include "adau/adau1701.h"
#include "periphery/gpio.h"

#include "ff.h"

#include "system.h"
#include "preset.h"
#include "eeprom.h"

#include "processing/amp_imp.h"
#include "processing/compressor.h"
#include "processing/eq.h"
#include "processing/filters.h"
#include "processing/reverb.h"
#include "processing/sound_processing.h"

#include "tasks/uitask.h"

extern ParametricEq parametricEq0;

extern char __CCM_BSS__ buff[];
char hex[3] = { 0, 0, 0 };
uint16_t imp_count = 0;

// первый аргумент - имя файла(актуально для второго 0 ) второй - 0 это запись файла импульса , данные идут побайтно с подтверждением ,
// 1 это загрузка импульса - данные идут семплами(по 3 байта начиная с младшева)

volatile uint32_t buff_size = rev_size * sizeof(float);
volatile uint32_t stream_pos;

static void read_name_comm_handler(TReadLine *rl,
		TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	ir_path_data_t path_data;
	EEPROM_GetPresetCabPath(bank_pres[0], bank_pres[1], path_data);
	msg_console("%s\r%s\n", args[0], path_data.irFileName.c_str());
}

static void rns_comm_handler(TReadLine *rl,
		TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	msg_console("rns\r");
	for (int b = 0; b < 4; b++)
		for (int p = 0; p < 4; p++) {
			save_data_t load_data;
			ir_path_data_t link_data;
			EEPROM_LoadPreset(b, p, load_data, link_data);
			EEPROM_GetPresetCabPath(b, p, link_data);
			msg_console("%s\n0%d\n", link_data.irFileName.c_str(),
					load_data.parametersData.cab_sim_on);
		}
	msg_console("END\n");
}

static void get_state_comm_handler(TReadLine *rl,
		TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	msg_console("%s\r", args[0]);

	uint8_t legacy_preset_data[128];

	if (count == 1) {
		for (size_t i = 0; i < pdCount; i++) {
			PRESET_LegacyFromModern((preset_data_legacy_t*) legacy_preset_data,
					&current_preset);
			i2hex(legacy_preset_data[i], hex);
			msg_console("%s", hex);
		}
		msg_console("\n");
		return;
	}
	size_t a = 0;
	char w;
	int c;

	do {
		rl->RecvChar(c);
		if (c == '\r') {
			PRESET_SetDspParameters();
			msg_console("gsEND\n");
			return;
		}

		if (c > 57)
			c -= 39;
		w = (c - '0') << 4;
		rl->RecvChar(c);
		if (c == '\r') {
			msg_console("SYNC ERROR\n");
			return;
		}
		if (c > 57)
			c -= 39;
		w |= c - '0';
		legacy_preset_data[a++] = w;

		PRESET_ModernFromLegacy(&current_preset,
				(preset_data_legacy_t*) legacy_preset_data);
	} while (1);
}

static void lpf_on_comm_handler(TReadLine *rl,
		TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	default_param_handler(&current_preset.eq0.lp_on, rl, args, count);
}

static void lpf_volume_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	char hex[3] = { 0, 0, 0 };
	uint8_t val;
	if (count > 0) {
		if (count == 2) {
			char *end;
			val = kgp_sdk_libc::strtol(args[1], &end, 16);
			current_preset.eq0.lp_freq = powf(195 - val, 2.0f)
					* (19000.0f / powf(195.0f, 2.0f)) + 1000.0f;
			parametricEq0.setLPF(current_preset.eq0.lp_freq);
		}

		i2hex(val, hex);
		msg_console("%s %s\n", args[0], hex);
	}
}

static void hpf_on_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	default_param_handler(&current_preset.eq0.hp_on, rl, args, count);
}

static void hpf_volume_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	char hex[3] = { 0, 0, 0 };
	uint8_t val;
	if (count > 0) {
		if (count == 2) {
			char *end;
			val = kgp_sdk_libc::strtol(args[1], &end, 16);
			current_preset.eq0.hp_freq = val * (980.0f / 255.0f) + 20.0f;
			parametricEq0.setHPF(current_preset.eq0.hp_freq);
		}

		i2hex(val, hex);
		msg_console("%s %s\n", args[0], hex);
	}
}

static void eq_on_comm_handler(TReadLine *rl,
		TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	if (count > 0) {
		if (count == 2) {
			char *end;
			uint8_t val = kgp_sdk_libc::strtol(args[1], &end, 16);
			current_preset.eq0.parametric_on = val;
		}

		i2hex(current_preset.eq0.parametric_on, hex);
		msg_console("%s %s\n", args[0], hex);
	}
}

static void eq_volume_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	uint8_t band_num = args[1][0] - 48;
	if (count > 1) {
		if (count == 3) {
			char *end;
			uint32_t val = kgp_sdk_libc::strtol(args[2], &end, 16);
			current_preset.eq0.gain[band_num] = val;

			parametricEq0.filterInit(band_num, current_preset.eq0.freq[band_num], current_preset.eq0.Q[band_num]);
			parametricEq0. filterCalcCoefs(band_num, current_preset.eq0.gain[band_num], (ParametricEq::band_type_t) current_preset.eq0.band_type[band_num]);
		}
		i2hex(current_preset.eq0.gain[band_num], hex);
		msg_console("%s %d %s\r\n", args[0], band_num, hex);
	}
}

static void eq_freq_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	uint8_t band_num = args[1][0] - 48;

	if (count > 1) {
		if (count == 3) {
			char *end;
			int32_t val = kgp_sdk_libc::strtol(args[2], &end, 16);
			current_preset.eq0.freq[band_num] = ParametricEq::convertLegacyFreq(band_num, val);

			parametricEq0.filterInit(band_num, current_preset.eq0.freq[band_num], current_preset.eq0.Q[band_num]);
			parametricEq0. filterCalcCoefs(band_num, current_preset.eq0.gain[band_num], (ParametricEq::band_type_t) current_preset.eq0.band_type[band_num]);
		}
		i2hex(current_preset.eq0.freq[band_num], hex);
		msg_console("%s %d %s\r\n", args[0], band_num, hex);
	}
}

static void eq_q_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	uint8_t band_num = args[1][0] - 48;

	if (count > 1) {
		if (count == 3) {
			char *end;
			int32_t val = kgp_sdk_libc::strtol(args[2], &end, 16);
			current_preset.eq0.Q[band_num] = val;

			parametricEq0.filterInit(band_num, current_preset.eq0.freq[band_num], current_preset.eq0.Q[band_num]);
						parametricEq0. filterCalcCoefs(band_num, current_preset.eq0.gain[band_num], (ParametricEq::band_type_t) current_preset.eq0.band_type[band_num]);
		}
		i2hex(current_preset.eq0.Q[band_num], hex);
		msg_console("%s %d %s\r\n", args[0], band_num, hex);
	}
}

static void eq_position_comm_handler(TReadLine *rl,
		TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	msg_console("%s", args[0]);
	if (count == 1) {
		i2hex(0, hex);
		msg_console("%s\n", hex);
		return;
	}

	return; // don't do anything in gen2 firmware
	char *end;
	uint32_t val = kgp_sdk_libc::strtol(args[1], &end, 16);
	if (val) {
		DSP_set_module_to_processing_stage(BYPASS, 0);
		DSP_set_module_to_processing_stage(CM, 1);
		DSP_set_module_to_processing_stage(EQ0, 2);
		DSP_set_module_to_processing_stage(PR, 3);
		DSP_set_module_to_processing_stage(PA, 4);
		DSP_set_module_to_processing_stage(IR, 5);
		DSP_set_module_to_processing_stage(HP, 6);
		DSP_set_module_to_processing_stage(LP, 7);
		DSP_set_module_to_processing_stage(NG, 8);
	} else {
		DSP_set_module_to_processing_stage(BYPASS, 0);
		DSP_set_module_to_processing_stage(CM, 1);
		DSP_set_module_to_processing_stage(PR, 2);
		DSP_set_module_to_processing_stage(PA, 3);
		DSP_set_module_to_processing_stage(IR, 4);
		DSP_set_module_to_processing_stage(HP, 5);
		DSP_set_module_to_processing_stage(EQ0, 6);
		DSP_set_module_to_processing_stage(LP, 7);
		DSP_set_module_to_processing_stage(NG, 8);
	}

	msg_console("%s\n", hex);
}

static void esc_comm_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count)
{
	PRESET_Change();
	msg_console("%s\r\nEND\n", args[0]);
}

static void load_current_cab_command_handler(TReadLine *rl, TReadLine::const_symbol_type_ptr_t *args, const size_t count) {
	msg_console("%s\r\n", args[0]);
	ir_path_data_t link_data;
	EEPROM_GetPresetCabPath(bank_pres[0], bank_pres[1], link_data);
	PRESET_ActivateIr(link_data.irLinkPath + "/" + link_data.irFileName);
	msg_console("END\n");
}

//======================================================================================
void set_legacy_handlers(TReadLine *rl)
{
	rl->AddCommandHandler("rn", read_name_comm_handler);
	rl->AddCommandHandler("rns", rns_comm_handler);
	rl->AddCommandHandler("gs", get_state_comm_handler);

	rl->AddCommandHandler("esc", esc_comm_handler);
	rl->AddCommandHandler("lcc", load_current_cab_command_handler);

	// *****************params comm handlers********
	rl->AddCommandHandler("eqo", eq_on_comm_handler);
	rl->AddCommandHandler("eqp", eq_position_comm_handler);
	rl->AddCommandHandler("eqv", eq_volume_comm_handler);
	rl->AddCommandHandler("eqf", eq_freq_comm_handler);
	rl->AddCommandHandler("eqq", eq_q_comm_handler);

	rl->AddCommandHandler("lo", lpf_on_comm_handler);
	rl->AddCommandHandler("lv", lpf_volume_comm_handler);
	rl->AddCommandHandler("ho", hpf_on_comm_handler);
	rl->AddCommandHandler("hv", hpf_volume_comm_handler);
}
//------------------------------------------------------------------------------
