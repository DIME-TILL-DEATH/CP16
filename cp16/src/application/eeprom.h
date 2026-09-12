#pragma once

#include "appdefs.h"
#include "console.h"
#include "preset.h"
#include "ff.h"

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


extern uint8_t impulse_buffer[];
extern char name_buf[];

extern uint8_t bank_pres[];

enum bank_pres_field_t {
	bpf_bank = 0, bpf_preset = 1
};

inline auto decode_preset(const uint32_t val) {
	struct bank_preset_t {
		uint8_t bank;
		uint8_t preset;
	} bp = { (val >> 4) & 0xf, val & 0xf };
	return bp;
}

inline void decode_preset(uint8_t *bp, const uint32_t val) {
	auto [bank, preset] = decode_preset(val);
	bp[bpf_bank] = bank;
	bp[bpf_preset] = preset;
}


float convertToFloat(uint8_t* in);


void EEPROM_FolderInit();
FRESULT EEPROM_FsFormat();

void EEPROM_SaveSys();
void EEPROM_UpdateFirmwareString();

void EEPROM_LoadPreset(uint8_t bank, uint8_t preset, save_data_t &save_data, ir_path_data_t &ir_link);
void EEPROM_SavePreset();

bool EEPROM_GetPresetIrLink(uint8_t bank, uint8_t preset, ir_path_data_t &outIrLink);
void EEPROM_GetPresetCabPath(uint8_t bank, uint8_t preset, ir_path_data_t &outCabPath);
bool EEPROM_LoadIr(float *cabData, const std::emb_string &irFilePath, std::emb_string &err_msg);
void EEPROM_GetCurrentIrInfo(ir_path_data_t &outIrData, int32_t &resultSize);
bool EEPROM_GetDirWavNames(const std::emb_string &dirPath, list<std::emb_string> &fileNamesList, TReadLine *rl);

bool EEPROM_CopyFile(emb_string &err_msg, const emb_string &srcPath, const emb_string &dstPath);
bool EEPROM_DeleteFile(const char *file_name);

bool EEPROM_ConsoleOutCurrentCab(std::emb_string &err_msg, TReadLine *rl);
bool EEPROM_ConsoleWriteFile(std::emb_string &err_msg, TReadLine *rl, const char *file_name);

