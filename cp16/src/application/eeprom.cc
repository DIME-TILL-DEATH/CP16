#include "eeprom.h"

#include <list.h>
#include "console.h"
#include "preset.h"
#include "system.h"
#include "adau/adau1701.h"

constexpr char volume_label[] = FIRMWARE_NAME;

float convertToFloat(uint8_t *in) {
	int32_t d = 0;
	float out;
	d |= (in[0]) << 8;
	d |= (in[1]) << 16;
	d |= (in[2]) << 24;

	d = d / 256;
	out = d / 8388607.0f;
	return out;
}

void init_file_info(FILINFO &fileInfo) {
#if _USE_LFN
	const size_t sz = _MAX_LFN + 1;
	char *lfn = new char[sz]; /* Buffer to store the LFN */
	fileInfo.lfname = lfn;
	fileInfo.lfsize = sz;
#endif
}

void free_file_info(FILINFO &fileInfo) {
#if _USE_LFN
	free(fileInfo.lfname);
#endif
}

void EEPROM_FolderInit(void) {
	FRESULT res;
	DIR dir;
	FATFS fs;
	FIL file;
	UINT bytes_readed;
	FILINFO fno;

#if _USE_LFN
	const size_t sz = _MAX_LFN + 1;
	char *lfn = new char[sz]; /* Buffer to store the LFN */
	fno.lfname = lfn;
	fno.lfsize = sz;
#endif

	if (f_mount(&fs, "0:", 1) != FR_OK) {
		f_mkfs("0:", 0, 0);
		f_setlabel(volume_label);
		f_mount(&fs, "0:", 1);
	}

	emb_string hl_dir;
	hl_dir = "/ir_library";
	res = f_opendir(&dir, hl_dir.c_str());
	f_closedir(&dir);
	if (res != FR_OK)
		res = f_mkdir(hl_dir.c_str());

	for (size_t i = 0; i < 4; i++) {
		hl_dir = "/Bank_";
		hl_dir += i;
		res = f_opendir(&dir, hl_dir.c_str());
		f_closedir(&dir);
		if (res != FR_OK)
			res = f_mkdir(hl_dir.c_str());

		emb_string ll_dir;
		uint8_t z = 0;
		for (size_t j = 0; j < 4; j++) {
			ll_dir = hl_dir + "/Preset_";
			ll_dir += j;
			res = f_opendir(&dir, ll_dir.c_str());

			if (res != FR_OK)
				res = f_mkdir(ll_dir.c_str());
			ll_dir += "/preset.pan";
			res = f_open(&file, ll_dir.c_str(),
					FA_READ | FA_WRITE | FA_OPEN_ALWAYS);

			if (file.fsize == 0)
				f_write(&file, &default_legacy_preset,
						sizeof(preset_data_legacy_t), &bytes_readed);
			f_close(&file);

			while (1) {
				res = f_readdir(&dir, &fno);
				if ((res != FR_OK) || (fno.fname[0] == 0))
					break;
				if (fno.fname[0] != 46)
					z += 1;
			}

			z -= 1;
			f_closedir(&dir);
		}
	}

	res = f_open(&file, "/system.pan", FA_READ | FA_WRITE | FA_OPEN_ALWAYS);
	f_read(&file, &system_parameters, sizeof(system_parameters), &bytes_readed);

#ifdef __LA3_MOD__
	if(bytes_readed < sizeof(system_parameters_t)) // запись map0, map1 по умолчанию
	{
		system_parameters.la3_cln_preset = 0x00;
		system_parameters.la3_drv_preset = 0x20;
	}
#endif

#if _USE_LFN
	free(lfn);
#endif

	f_close(&file);
	f_mount(0, "0:", 0);
}

void EEPROM_SaveSys(void) {
	FATFS fs;
	FIL file;
	UINT bytes_written;
	DWORD seek = 0;
	f_mount(&fs, "0:", 1);
	f_open(&file, "/system.pan", FA_WRITE);
	f_lseek(&file, seek);
	f_write(&file, &system_parameters, sizeof(system_parameters), &bytes_written);
	f_sync(&file);
	f_close(&file);
	f_mount(0, "0:", 0);
}

void EEPROM_UpdateFirmwareString()
{
	const char ver[] = FIRMWARE_VER;
	const char dev[] = FIRMWARE_NAME;
	char version_string[FIRMWARE_STRING_SIZE] = { 0 };

	kgp_sdk_libc::strcpy(version_string, dev);
	version_string[kgp_sdk_libc::strlen(dev)] = '.';
	kgp_sdk_libc::strcpy(version_string + kgp_sdk_libc::strlen(dev) + 1, ver);

	if (kgp_sdk_libc::strcmp(version_string, system_parameters.firmware_version))
	{
		system_parameters.eol_symb = '\n';
		kgp_sdk_libc::memset(system_parameters.firmware_version, 0, FIRMWARE_STRING_SIZE);
		kgp_sdk_libc::strcpy(system_parameters.firmware_version, version_string);

		EEPROM_SaveSys();
	}
}

static inline bool dir_get_wav(const emb_string &dir_name,
		std::emb_string &wav_file_name) {
	FILINFO fno;
	DIR dir;
	char *fn; /* This function assumes non-Unicode configuration */

#if _USE_LFN
	const size_t sz = _MAX_LFN + 1;
	char *lfn = new char[sz]; /* Buffer to store the LFN */
	fno.lfname = lfn;
	fno.lfsize = sz;
#endif

	bool result = false;

	FRESULT res = f_opendir(&dir, dir_name.c_str()); /* Open the directory */
	if (res == FR_OK) {
		for (;;) {
			res = f_readdir(&dir, &fno); /* Read a directory item */
			if (res != FR_OK || fno.fname[0] == 0) {
				result = false; /* Break on error or end of dir */
				break;
			}

#if _USE_LFN
			fn = *fno.lfname ? fno.lfname : fno.fname;
#else
				fn = fno.fname;
			#endif
			if (fno.fattrib & AM_DIR)
				continue;
			else { /* It is a directory */
				emb_string fn_name = fn;
				reverse(fn_name.begin(), fn_name.end());
				emb_string tmp = "vaw.";
				if (fn_name.find(tmp) == 0) {
					fn_name = dir_name;
					fn_name += "/";
					fn_name += fn;

					// current cab file name output
					wav_file_name = fn;
					result = true;
					break;
				}
			}
		}
	}

	delete[] lfn;
	f_closedir(&dir);

	return result;
}

bool EEPROM_ConsoleOutCurrentCab(std::emb_string &err_msg, TReadLine *rl) {
	bool result = false;

	FATFS fs;
	FRESULT res;
	FIL file;
//	UINT f_size;
	res = f_mount(&fs, "0:", 1);

	emb_string dir_name;
	emb_string file_name;
	dir_name = "/Bank_";
	dir_name += (size_t) bank_pres[0];

	dir_name += "/Preset_";
	dir_name += (size_t) bank_pres[1];

	emb_string ret_msg = "\nFILE_NOT_FIND\n";
	result = dir_get_wav(dir_name, file_name);

	if (res == FR_OK) {
		emb_string file_path = dir_name + "/" + file_name;

		res = f_open(&file, file_path.c_str(), FA_READ);
		if (res == FR_OK) {
			char hex[3] = { 0, 0, 0 };
			UINT br = 0;
			char byte;

			msg_console("%s %d\n", file_name.c_str(), f_size(&file));
			TTask::Delay(1);

			while (1) {
				res = f_read(&file, &byte, 1, &br);

				if (res != FR_OK) {
					result = false;
					ret_msg = "\nERROR\n";
					break;
				}
				if (br != 1) {
					result = true;
					ret_msg = "\nEND\n";
					break;
				}

				i2hex(byte, hex);
				msg_console("%s", hex);
				TTask::Delay(1);
			}
			f_close(&file);
		}
	}

	msg_console("%s", ret_msg.c_str());

	f_mount(0, "0:", 0);
	return result;
}

FRESULT EEPROM_FsFormat()
{
	FRESULT res;
	FATFS fs;
	if ((res = f_mount(&fs, "0:", 1)) == FR_OK) {
		if ((res = f_mkfs("0:", 0, 0)) == FR_OK)
		{
			string tmp = volume_label;
			tmp.erase(std::remove(tmp.begin(), tmp.end(), '.'), tmp.end());

			if((res = f_setlabel(tmp.c_str())) == FR_OK)
				res = f_mount(0, "0:", 1);
		}
	}
	return res;
}

bool EEPROM_DeleteFile(const char *file_name)
{
	FRESULT res;
	FATFS fs;
	if ((res = f_mount(&fs, "0:", 1)) == FR_OK) {
		res = f_unlink(file_name);
		res = f_mount(0, "0:", 1);
	}
	return res == FR_OK;
}

bool EEPROM_ConsoleWriteFile(std::emb_string &err_msg, TReadLine *rl, const char *file_name)
{
	constexpr size_t chunk_buff_size = 2048;
	char *chunk = new char[chunk_buff_size];
	if (!chunk) {
		msg_console("BUF_ALLOC_ERROR\n");
		return false;
	}

	// запрос размера куска файла
	{
		char size_str[16];
		kgp_sdk_libc::uitoa(chunk_buff_size, size_str, 10);
		rl->SendString("CHUNK_MAX_SIZE_");
		rl->SendString(size_str);
		rl->SendString("\n");

	}

	std::emb_string str;
	FRESULT res;
	FATFS fs;
	FIL file;
	if ((res = f_mount(&fs, "0:", 1)) == FR_OK) {
		// запись файла
		if ((res = f_open(&file, file_name, FA_CREATE_ALWAYS | FA_WRITE))
				== FR_OK) {
			UINT bytes;

			uint8_t attempts = 0;
			while (1) {
				// запрос размера
				rl->SendString("REQUEST_CHUNK_SIZE\n");
				// прием размера куска
				rl->RecvLine(str);

				char *end;
				uint32_t chunk_size = kgp_sdk_libc::strtol(str.c_str(), &end,
						10);

				if (chunk_size > chunk_buff_size) {
					res = f_close(&file);
					rl->SendString("CHUNK_IS_TOO_BIG\r\n");
					break;
				}

				if (chunk_size == 0) {

					if (end == str.c_str()) {
						rl->SendString("END_PTR\n");
						continue;
					} else {
						if (attempts < 3) {
							attempts++;
							rl->SendString("ZERO_SIZE_RECIEVED\n");
							continue;
						} else {
							res = f_close(&file);
							break;
						}
					}
				}
				// прием куска данных
				rl->RecvBuf(chunk, chunk_size);
				res = f_write(&file, chunk, chunk_size, &bytes);
			}
		}

		if (res == FR_OK)
			res = f_mount(0, "0:", 1);
		else
			f_mount(0, "0:", 1);
	}

	delete[] chunk;

	msg_console("%s\n", f_err2str(res));
	return res == FR_OK;
}

void EEPROM_LoadPreset(uint8_t bank, uint8_t preset, save_data_t &loaded_data,
		ir_path_data_t &ir_link) {
	FATFS fs;

	FIL file;
	UINT f_size;

	f_mount(&fs, "0:", 1);

	emb_string dir_name;
	emb_string file_name;
	dir_name = "/Bank_";
	dir_name += (size_t) bank;
	dir_name += "/Preset_";
	dir_name += (size_t) preset;

	file_name = dir_name + "/preset.pa2";

	bool valid = false;
	if (f_open(&file, file_name.c_str(), FA_READ) == FR_OK)
	{
		valid = f_read(&file, &loaded_data, sizeof(loaded_data), &f_size) == FR_OK
				&& f_size == sizeof(loaded_data);
		f_close(&file);
	}
	if (!valid)
	{
		preset_data_legacy_t legacy{};
		file_name = dir_name + "/preset.pan";
		if (f_open(&file, file_name.c_str(), FA_READ) == FR_OK)
		{
			valid = f_read(&file, &legacy, sizeof(legacy), &f_size) == FR_OK
					&& f_size == sizeof(legacy);
			f_close(&file);
		}
		PRESET_ModernFromLegacy(&loaded_data.parametersData, valid ? &legacy : &default_legacy_preset);
		kgp_sdk_libc::memset(loaded_data.name, 0, PRESET_NAME_LENGTH);
	}
	loaded_data.name[PRESET_NAME_LENGTH - 1] = 0;
	f_mount(0, "0:", 0);

	// GetPresetIrLink mounts its own filesystem. Close the first one first.
	if (!EEPROM_GetPresetIrLink(bank, preset, ir_link)) {
		ir_link.irFileName.clear();
		ir_link.irLinkPath.clear();
	}
}

void EEPROM_SavePreset(void) {
	FATFS fs;
	FIL file;
	UINT f_size;
	DWORD seek = 0;

	f_mount(&fs, "0:", 1);

	emb_string dir_name;
	emb_string file_name;
	dir_name = "/Bank_";
	dir_name += (size_t) bank_pres[0];
	dir_name += "/Preset_";
	dir_name += (size_t) bank_pres[1];
	file_name = dir_name + "/preset.pan";

	// write legacy data. backward compatibility
	f_open(&file, file_name.c_str(), FA_WRITE);

	uint8_t legacy_preset_data[128];
	PRESET_LegacyFromModern((preset_data_legacy_t*) legacy_preset_data,
			&current_preset);

	f_lseek(&file, seek);
	f_write(&file, legacy_preset_data, sizeof(preset_data_legacy_t), &f_size);
	f_sync(&file);
	f_close(&file);

	// write gen2 data
	file_name = dir_name + "/preset.pa2";
	f_open(&file, file_name.c_str(), FA_READ | FA_WRITE | FA_OPEN_ALWAYS);

	save_data_t save_data;
	kgp_sdk_libc::memcpy(&save_data.parametersData, &current_preset,
			sizeof(preset_data_t));
	kgp_sdk_libc::memcpy(save_data.name, current_preset_name,
			PRESET_NAME_LENGTH);

	f_lseek(&file, seek);
	f_write(&file, &save_data, sizeof(save_data_t), &f_size);
	f_sync(&file);
	f_close(&file);

	// write link data
	if (current_ir_link.irFileName != "") {
		file_name = dir_name + "/ir.lnk";
		f_open(&file, file_name.c_str(), FA_WRITE | FA_CREATE_ALWAYS);
		f_puts(current_ir_link.irFileName.c_str(), &file);
		f_puts("\n", &file);
		f_puts(current_ir_link.irLinkPath.c_str(), &file);
		f_sync(&file);
		f_close(&file);
	}

	f_mount(0, "0:", 0);
}

bool EEPROM_GetPresetIrLink(uint8_t bank, uint8_t preset, ir_path_data_t &outIrLink)
{
	FATFS fs;
	FRESULT res;
	f_mount(&fs, "0:", 1);

	bool result = false;

	emb_string dirName;
	emb_string irFilePath;
	dirName = "/Bank_";
	dirName += (size_t) bank; //bank_pres[0];
	dirName += "/Preset_";
	dirName += (size_t) preset; //bank_pres[1];

	FIL file;
	emb_string linkFilePath = dirName + "/" + "ir.lnk";
	res = f_open(&file, linkFilePath.c_str(), FA_READ);
	if (res == FR_OK)
	{
		TCHAR buf[256];
		ir_path_data_t linkData;
		bool valid = f_gets(buf, sizeof(buf), &file) != nullptr;
		if (valid)
		{
			buf[kgp_sdk_libc::strcspn(buf, "\r\n")] = 0;
			linkData.irFileName = buf;
			valid = buf[0] && f_gets(buf, sizeof(buf), &file);
		}
		if (valid)
		{
			buf[kgp_sdk_libc::strcspn(buf, "\r\n")] = 0;
			linkData.irLinkPath = buf;
		}
		f_close(&file);
		if (!valid)
		{
			f_mount(0, "0:", 0);
			return false;
		}

		emb_string irFilePath = linkData.irLinkPath + "/" + linkData.irFileName;

		res = f_open(&file, irFilePath.c_str(), FA_READ);
		if (res == FR_OK) {
			outIrLink.irFileName = linkData.irFileName;
			outIrLink.irLinkPath = linkData.irLinkPath;
			f_close(&file);
			result = true; // wav file exists
		}
	}
	f_mount(0, "0:", 0);
	return result;
}

void EEPROM_GetPresetCabPath(uint8_t bank, uint8_t preset, ir_path_data_t &outCabPath)
{
	if(bank == bank_pres[0] && preset == bank_pres[1]) // data in RAM, not on the flash
	{
		if (current_ir_link.irFileName != "")
		{
			outCabPath = current_ir_link;
			return;
		}
	}
	else
	{
		ir_path_data_t irLinkData;
		if (EEPROM_GetPresetIrLink(bank, preset, irLinkData))
		{
			outCabPath = irLinkData;
			return;
		}
	}

	FATFS fs;
	FRESULT res;
	f_mount(&fs, "0:", 1);

	emb_string dirName;
	dirName = "/Bank_";
	dirName += (size_t) bank; //bank_pres[0];
	dirName += "/Preset_";
	dirName += (size_t) preset; //bank_pres[1];

	// load WAV file
	FILINFO fileInfo;
	init_file_info(fileInfo);
	DIR dir;

	res = f_findfirst(&dir, &fileInfo, dirName.c_str(), "*.wav");
	if (res == FR_OK && fileInfo.fname[0])
	{
#if _USE_LFN
		char *fn = *fileInfo.lfname ? fileInfo.lfname : fileInfo.fname;
#else
		char* fn = fileInfo.fname;
	#endif
		outCabPath.irFileName = fn;
		outCabPath.irLinkPath = dirName;
	}
	else
	{
		outCabPath.irFileName.clear();
		outCabPath.irLinkPath.clear();
	}

	free_file_info(fileInfo);
	f_closedir(&dir);
	f_mount(0, "0:", 0);
}

bool EEPROM_GetDirWavNames(const std::emb_string &dirPath, list<std::emb_string> &fileNamesList, TReadLine *rl)
{
	FATFS fs;
	f_mount(&fs, "0:", 1);

	FRESULT res;

	DIR dir;
	FILINFO fileInfo;
	init_file_info(fileInfo);

	res = f_opendir(&dir, dirPath.c_str());
	if (res != FR_OK) {
		free_file_info(fileInfo);
		f_mount(0, "0:", 0);
		return false;
	}
	res = f_readdir(&dir, &fileInfo);

	while (res == FR_OK && fileInfo.fname[0]) {
#if _USE_LFN
		char *fn = *fileInfo.lfname ? fileInfo.lfname : fileInfo.fname;
#else
		char* fn = fileInfo.fname;
	#endif

		emb_string reversedName = fn;
		reverse(reversedName.begin(), reversedName.end());
		if (reversedName.find("vaw.") == 0) {
			fileNamesList.push_back(fn);
		}

		res = f_readdir(&dir, &fileInfo); /* Search for next item */
	}

	free_file_info(fileInfo);
	f_closedir(&dir);
	f_mount(0, "0:", 0);
	return true;
}

void EEPROM_GetCurrentIrInfo(ir_path_data_t &outIrData, int32_t &resultSize) {
	FATFS fs;
	f_mount(&fs, "0:", 1);

	emb_string filePath = current_ir_link.irLinkPath + "/"
			+ current_ir_link.irFileName;
	FIL file;
	FRESULT res = f_open(&file, filePath.c_str(), FA_READ);
	if (res == FR_OK) {
		outIrData = current_ir_link;
		resultSize = file.fsize;

		f_close(&file);
		f_mount(0, "0:", 0);
	} else {
		emb_string dirName;
		dirName = "/Bank_";
		dirName += (size_t) bank_pres[0];
		dirName += "/Preset_";
		dirName += (size_t) bank_pres[1];

		DIR dir;
		FILINFO fileInfo;
		init_file_info(fileInfo);

		f_opendir(&dir, dirName.c_str());
		res = f_findfirst(&dir, &fileInfo, dirName.c_str(), "*.wav");
		if (res == FR_OK) {
#if _USE_LFN
			char *fn = *fileInfo.lfname ? fileInfo.lfname : fileInfo.fname;
#else
			char* fn = fileInfo.fname;
		#endif
			outIrData.irFileName = fn;
			outIrData.irLinkPath.clear();
			resultSize = fileInfo.fsize;
		} else {
			outIrData.irFileName.clear();
			outIrData.irLinkPath.clear();
			resultSize = -1;
		}

		free_file_info(fileInfo);
		f_closedir(&dir);
		f_mount(0, "0:", 0);
	}
}

// PCM WAV, little endian. Some exported cabinets have a RIFF length
// larger than the actual file but still contain every tap the DSP needs.
static bool readCab(FIL &file, float *cabData)
{
	UINT br;
	auto read = [&](void *dst, UINT size) {
		return f_read(&file, dst, size, &br) == FR_OK && br == size;
	};
	uint32_t header[3];
	if (!read(header, sizeof(header)) || header[0] != 0x46464952 || header[2] != 0x45564157)
		return false; // RIFF, WAVE

	bool pcm = false;
	uint32_t chunk[2];
	while (read(chunk, sizeof(chunk)))
	{
		const uint32_t size = chunk[1];
		const uint32_t start = f_tell(&file);
		if (chunk[0] == 0x61746164) // data
		{
			if (!pcm || !size || size % 3) return false;
			const unsigned taps = size / 3 < DSP_FIR_SIZE ? size / 3 : DSP_FIR_SIZE;
			uint8_t bytes[3];
			for (unsigned i = 0; i < taps; ++i)
			{
				if (!read(bytes, sizeof(bytes))) return false;
				cabData[i] = convertToFloat(bytes);
			}
			for (unsigned i = taps; i < DSP_FIR_SIZE; ++i) cabData[i] = 0;
			return true;
		}
		if (size > f_size(&file) - start || (size & 1U) > f_size(&file) - start - size)
			return false;
		if (chunk[0] == 0x20746d66) // fmt
		{
			uint16_t fmt[8];
			if (size < sizeof(fmt) || !read(fmt, sizeof(fmt))) return false;
			pcm = fmt[0] == 1 && fmt[1] == 1 && fmt[2] == 48000 && fmt[3] == 0
					&& fmt[6] == 3 && fmt[7] == 24;
		}
		if (f_lseek(&file, start + size + (size & 1U)) != FR_OK) return false;
	}
	return false;
}

bool EEPROM_LoadIr(float *cabData, const std::emb_string &irFilePath, std::emb_string &err_msg)
{
	FATFS fs;
	FIL file;
	bool ok = false;
	if (f_mount(&fs, "0:", 1) == FR_OK && f_open(&file, irFilePath.c_str(), FA_READ) == FR_OK)
	{
		ok = readCab(file, cabData);
		f_close(&file);
	}
	f_mount(0, "0:", 0);
	err_msg = ok ? "read cab data OK" : "missing, unsupported or short WAV";
	return ok;
}

//-----------------------------FILE MANAGEMENT-------------------------------------------------
bool EEPROM_CopyFile(emb_string &errMsg, const emb_string &srcPath,
		const emb_string &dstPath) {
	FATFS fs;
	FRESULT res;

	f_mount(&fs, "0:", 1);

	FIL f_src;
	FIL f_dst;

	res = f_open(&f_src, srcPath.c_str(), FA_READ);
	if (res != FR_OK) {
		errMsg = "SRC_PATH_UNAVALIABLE";
		return false;
	}

	res = f_open(&f_dst, dstPath.c_str(), FA_WRITE | FA_OPEN_ALWAYS); //FA_CREATE_NEW );
	if (res != FR_OK) {
		errMsg = "DST_PATH_UNAVALIABLE";
		return false;
	}

	char *cb = new char[_MIN_SS];

	res = f_lseek(&f_src, 0);
	res = f_lseek(&f_dst, 0);

	UINT br;
	UINT bw;
	do {
		f_read(&f_src, cb, _MIN_SS, &br);
		if (br)
			f_write(&f_dst, cb, br, &bw);
	} while (br == _MIN_SS);

	delete[] cb;

	f_close(&f_src);
	f_close(&f_dst);

	f_mount(0, "0:", 0);
	return true;
}
