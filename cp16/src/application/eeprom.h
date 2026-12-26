#pragma once

#include "appdefs.h"
#include "console.h"
#include "preset.h"
#include "ff.h"



float convertToFloat(uint8_t* in);


void EEPROM_FolderInit();
bool EEPROM_StorageReady();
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

