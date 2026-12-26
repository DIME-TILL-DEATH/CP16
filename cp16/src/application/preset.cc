#include "preset.h"

#include "eeprom.h"
#include "system.h"

#include "adau/adau1701.h"
#include "periphery/debug_led.h"
#include "periphery/gpio.h"

#include "processing/sound_processing.h"
#include "processing/eq.h"
#include "processing/fades.h"
#include "processing/chorus.h"
#include "processing/compressor.h"
#include "processing/delay.h"
#include "processing/eq.h"
#include "processing/fades.h"
#include "processing/filters.h"
#include "processing/pa.h"
#include "processing/phaser.h"
#include "processing/sound_processing.h"
#include "processing/tremolo.h"

#include "tasks/uitask.h"

float __CCM_BSS__ cab_data[1024];
char __CCM_BSS__ loadedCab[256];

char current_preset_name[PRESET_NAME_LENGTH];
preset_data_legacy_t __CCM_BSS__ default_legacy_preset;
preset_data_t __CCM_BSS__ current_preset;
ir_path_data_t current_ir_link;

void PRESET_Init()
{
	kgp_sdk_libc::memset(&default_legacy_preset, 0, sizeof(preset_data_legacy_t));

	default_legacy_preset.eq_band_vol[0] = 15;
	default_legacy_preset.eq_band_vol[1] = 15;
	default_legacy_preset.eq_band_vol[2] = 15;
	default_legacy_preset.eq_band_vol[3] = 15;
	default_legacy_preset.eq_band_vol[4] = 15;

	default_legacy_preset.preset_volume = 20;

	default_legacy_preset.cab_on = 1;

	default_legacy_preset.amp_volume = 16;
	default_legacy_preset.amp_slave = 16;

	default_legacy_preset.preamp_volume = 25;
}

void PRESET_ModernFromLegacy(preset_data_t *dst_preset, const preset_data_legacy_t *src_preset)
{

	kgp_sdk_libc::memset(dst_preset, 0, sizeof(preset_data_t));

	if (src_preset->eq_pre) {
		dst_preset->modules_order[0] = CM;
		dst_preset->modules_order[1] = EQ0;
		dst_preset->modules_order[2] = PR;
		dst_preset->modules_order[3] = PA;
		dst_preset->modules_order[4] = IR;
		dst_preset->modules_order[5] = NG;
	} else {
		dst_preset->modules_order[0] = CM;
		dst_preset->modules_order[1] = PR;
		dst_preset->modules_order[2] = PA;
		dst_preset->modules_order[3] = IR;
		dst_preset->modules_order[4] = EQ0;
		dst_preset->modules_order[5] = NG;
	}

	dst_preset->reverb_config[0] = BYPASS;
	dst_preset->reverb_config[1] = ER_MONO;

	dst_preset->ir_send_level = 32;
	dst_preset->volume = src_preset->preset_volume;

	dst_preset->gate.on = src_preset->gate_on;
	dst_preset->gate.threshold = src_preset->gate_threshold;
	dst_preset->gate.decay = src_preset->gate_decay;

	dst_preset->compressor.on = src_preset->compressor_on;
	dst_preset->compressor.sustain = src_preset->compressor_sustain;
	dst_preset->compressor.volume = src_preset->compressor_volume;

	dst_preset->preamp.on = src_preset->preamp_on;
	dst_preset->preamp.volume = src_preset->preamp_volume;
	dst_preset->preamp.low = src_preset->preamp_low;
	dst_preset->preamp.mid = src_preset->preamp_mid;
	dst_preset->preamp.high = src_preset->preamp_high;

	dst_preset->power_amp.on = src_preset->amp_on;
	dst_preset->power_amp.volume = src_preset->amp_volume;
	dst_preset->power_amp.slave = src_preset->amp_slave;
	dst_preset->power_amp.type = src_preset->amp_type;
	dst_preset->power_amp.presence_on = src_preset->presence_on;
	dst_preset->power_amp.presence_vol = src_preset->presence_vol;

	dst_preset->eq0.parametric_on = src_preset->eq_on;
	for (int i = 0; i < 5; i++) {

		dst_preset->eq0.gain[i] = src_preset->eq_band_vol[i] - 15;
		dst_preset->eq0.freq[i] = ParametricEq::convertLegacyFreq(i, src_preset->eq_freq[i]);
		dst_preset->eq0.Q[i] = (int8_t)(src_preset->eq_Q[i]);
	}
	dst_preset->eq0.hp_on = src_preset->hp_on;
	dst_preset->eq0.hp_freq = src_preset->hp_freq * (980.0f / 255.0f) + 20.0f;
	dst_preset->eq0.lp_on = src_preset->lp_on;
	dst_preset->eq0.lp_freq = powf(195 - src_preset->lp_freq, 2.0f)
			* (19000.0f / powf(195.0f, 2.0f)) + 1000.0f;

	for (int i = 0; i < 5; i++) {
		dst_preset->eq1.gain[i] = 0;
		dst_preset->eq1.freq[i] = ParametricEq::convertLegacyFreq(i, 0);
		dst_preset->eq1.Q[i] = 0;
	}

	dst_preset->eq1.hp_freq = 20;
	dst_preset->eq1.lp_freq = 20000;

	dst_preset->cab_sim_on = src_preset->cab_on;

	dst_preset->tremolo.depth = 63;
	dst_preset->tremolo.rate = 63;
	dst_preset->tremolo.form = 0;

	dst_preset->chorus.mix = 63;
	dst_preset->chorus.rate = 31;
	dst_preset->chorus.width = 74;

	dst_preset->phaser.mix = 63;
	dst_preset->phaser.rate = 50;
	dst_preset->phaser.center = 0;
	dst_preset->phaser.width = 55;

	dst_preset->delay.mix = 63;
	dst_preset->delay.time = 200;
	dst_preset->delay.feedback = 63;
	dst_preset->delay.hpf = 0;
	dst_preset->delay.lpf = 127;

	dst_preset->reverb.on = src_preset->early_on;
	dst_preset->reverb.type = src_preset->early_type;
	dst_preset->reverb.volume = src_preset->early_volume;
}

void PRESET_LegacyFromModern(preset_data_legacy_t *dst_preset, const preset_data_t *src_preset)
{
	dst_preset->preset_volume = src_preset->volume;

	dst_preset->gate_on = src_preset->gate.on;
	dst_preset->gate_threshold = src_preset->gate.threshold;
	dst_preset->gate_decay = src_preset->gate.decay;

	dst_preset->compressor_on = src_preset->compressor.on;
	dst_preset->compressor_sustain = src_preset->compressor.sustain;
	dst_preset->compressor_volume = src_preset->compressor.volume;

	dst_preset->preamp_on = src_preset->preamp.on;
	dst_preset->preamp_volume = src_preset->preamp.volume;
	dst_preset->preamp_low = src_preset->preamp.low;
	dst_preset->preamp_mid = src_preset->preamp.mid;
	dst_preset->preamp_high = src_preset->preamp.high;

	dst_preset->amp_on = src_preset->power_amp.on;
	dst_preset->amp_volume = src_preset->power_amp.volume;
	dst_preset->amp_slave = src_preset->power_amp.slave;
	dst_preset->amp_type = src_preset->power_amp.type;

	dst_preset->presence_on = src_preset->power_amp.presence_on;
	dst_preset->presence_vol = src_preset->power_amp.presence_vol;

	dst_preset->eq_on = src_preset->eq0.parametric_on;
	for (int i = 0; i < 5; i++) {
		// backward compatibility does not support
		dst_preset->eq_band_vol[i] = 15; //src_preset->eq1.gain[i];
		dst_preset->eq_freq[i] = legacyCenterFreq[i]; //src_preset->eq1.freq[i];
		dst_preset->eq_Q[i] = 0; //src_preset->eq1.Q[i];
	}
	dst_preset->hp_on = src_preset->eq0.hp_on;
	dst_preset->hp_freq = src_preset->eq0.hp_freq;
	dst_preset->lp_on = src_preset->eq0.lp_on;
	dst_preset->lp_freq = src_preset->eq0.lp_freq;

	dst_preset->cab_on = src_preset->cab_sim_on;

	dst_preset->early_on = src_preset->reverb.on;
	dst_preset->early_type = src_preset->reverb.type;
	dst_preset->early_volume = src_preset->reverb.volume;
}

void PRESET_Change(void)
{
	FADES_Out();
	while (!FADES_isComplete());

	isPresetSwitching = true;
	__DMB();

	kgp_sdk_libc::memset(current_preset_name, 0, PRESET_NAME_LENGTH);

	// bank_pres already names the destination. Replace the old RAM link
	// before resolving the cabinet (including the local WAV fallback).
	const uint8_t bank = bank_pres[0], preset = bank_pres[1];
	save_data_t load_data{};
	EEPROM_LoadPreset(bank, preset, load_data, current_ir_link);
	ir_path_data_t link_data;
	EEPROM_GetPresetCabPath(bank, preset, link_data);
	PRESET_ActivateIr(link_data.irLinkPath + "/" + link_data.irFileName);

	kgp_sdk_libc::memcpy(&current_preset, &load_data.parametersData, sizeof(preset_data_t));
	kgp_sdk_libc::memcpy(current_preset_name, load_data.name, PRESET_NAME_LENGTH);
	PRESET_SetDspParameters();

	__DMB();
	isPresetSwitching = false;
	FADES_In();
}

extern ParametricEq parametricEq0;
extern ParametricEq parametricEq1;
void PRESET_SetDspParameters()
{
	if (!current_preset.preamp.volume)
		current_preset.preamp.volume = 13;
	if (!current_preset.power_amp.slave)
		current_preset.power_amp.slave = 31;
	if (!current_preset.compressor.sustain)
		current_preset.compressor.sustain = 15;
	if (!current_preset.compressor.volume)
		current_preset.compressor.volume = 15;

	processing_params.preset_volume = powf(current_preset.volume, 2.0f) * (1.0f / powf(31.0f, 2.0f));
	processing_params.ir_send_volume = powf(current_preset.ir_send_level, 2.0f) * (1.0f / powf(31.0f, 2.0f));

	GATE_SetParameter(current_preset.gate.threshold << 8);
	GATE_SetParameter(1 | (current_preset.gate.decay << 8));

	COMPRESSOR_SetParameter(0 | (current_preset.compressor.sustain << 8));
	COMPRESSOR_SetParameter(2 | (current_preset.compressor.volume << 8));

	processing_params.pream_vol = powf(current_preset.preamp.volume, 2.0f)* (1.0f / powf(31.0f, 2.0f));
	preamp_param(PREAMP_LOW, current_preset.preamp.low);
	preamp_param(PREAMP_MID, current_preset.preamp.mid);
	preamp_param(PREAMP_HIGH, current_preset.preamp.high);

	processing_params.amp_vol = powf(current_preset.power_amp.volume, 2.0f)* (10.0f / powf(31.0f, 2.0f)) + 1.0f;
	processing_params.amp_slave = powf(current_preset.power_amp.slave, 4.0f)* (0.99f / powf(31.0f, 4.0f)) + 0.01f;
	PA_UpdateCoefficients(current_preset.power_amp.type);
	set_shelf(current_preset.power_amp.presence_vol * (31.0f / 31.0f));

	parametricEq0.recalcCoefficients();
	parametricEq1.recalcCoefficients();

	TREMOLO_SetParameters(TREMOLO_DEPTH, current_preset.tremolo.depth);
	TREMOLO_SetParameters(TREMOLO_RATE, current_preset.tremolo.rate);
	TREMOLO_SetParameters(TREMOLO_FORM, current_preset.tremolo.form);

	CHORUS_SetParameters(CHORUS_MIX, current_preset.chorus.mix);
	CHORUS_SetParameters(CHORUS_RATE, current_preset.chorus.rate);
	CHORUS_SetParameters(CHORUS_WIDTH, current_preset.chorus.width);
	CHORUS_SetParameters(CHORUS_HPF, current_preset.chorus.hpf);

	PHASER_SetParameters(PHASER_MIX, current_preset.phaser.mix);
	PHASER_SetParameters(PHASER_FEEDBACK, current_preset.phaser.feedback);
	PHASER_SetParameters(PHASER_RATE, current_preset.phaser.rate);
	PHASER_SetParameters(PHASER_WIDTH, current_preset.phaser.width);
	PHASER_SetParameters(PHASER_CENTER, current_preset.phaser.center);
	PHASER_SetParameters(PHASER_STAGES, current_preset.phaser.stages);

	DELAY_SetParameters(DELAY_TIME, current_preset.delay.time);
	DELAY_SetParameters(DELAY_MIX, current_preset.delay.mix);
	DELAY_SetParameters(DELAY_FEEDBACK, current_preset.delay.feedback);
	DELAY_SetParameters(DELAY_HPF, current_preset.delay.hpf);
	DELAY_SetParameters(DELAY_LPF, current_preset.delay.lpf);

	processing_params.ear_vol = current_preset.reverb.volume * (1.0 / 31.0);

	for(int i=0; i<MAX_PROCESSING_STAGES; i++){
		DSP_set_module_to_processing_stage((DSP_module_type_t)current_preset.modules_order[i], i);
	}

	DSP_config_reverb_section((DSP_module_type_t)current_preset.reverb_config[0], (DSP_module_type_t)current_preset.reverb_config[1]);
}

bool PRESET_ActivateIr(const emb_string &irFilePath)
{
	emb_string err_msg;
	PRESET_CleanCabData();
	if (!EEPROM_LoadIr(cab_data, irFilePath, err_msg) || !ADAU_UploadIr(cab_data))
	{
		processing_params.impulse_avaliable = 0;
		HW_LedPulseConfig(1);

		kgp_sdk_libc::memset(loadedCab, 0, 256); // debug info
		return false;
	}
	else
	{
		processing_params.impulse_avaliable = 1;
		HW_LedPulseConfig(0);

		const size_t n = irFilePath.length() < sizeof(loadedCab) ? irFilePath.length() : sizeof(loadedCab) - 1;
		kgp_sdk_libc::memcpy(loadedCab, irFilePath.c_str(), n);
		loadedCab[n] = 0;
		return true;
	}
}

void PRESET_CleanCabData()
{
	for (int i = 0; i < DSP_FIR_SIZE; i++)
		cab_data[i] = 0;
}
