from host_check import check, part
from io_mock import fat

check(fat, r"""
#define __LA3_MOD__
#include "preset.h"
#include "system.h"
preset_data_legacy_t default_legacy_preset{};
system_parameters_t system_parameters{};
struct DIR {};
int formats = 0;
const char volume_label[] = "LA3";
FRESULT f_opendir(DIR*, const char*) {return FR_OK;}
FRESULT f_closedir(DIR*) {return FR_OK;}
FRESULT f_mkdir(const char*) {return FR_OK;}
FRESULT f_read(FIL*, void*, UINT, UINT *n) {*n=0; return FR_OK;}
FRESULT f_mkfs(const char*, int, int) {++formats; return FR_OK;}
FRESULT f_setlabel(const char*) {return FR_OK;}
""", part('eeprom.cc', 'static bool volumeReady', 'void EEPROM_SaveSys'),
       part('eeprom.cc', 'FRESULT EEPROM_FsFormat', 'bool EEPROM_DeleteFile'), r"""
int main() {
    for(auto res : {FR_NO_FILESYSTEM, FR_DISK_ERR, FR_TIMEOUT}) {
        mountResult = res;
        EEPROM_FolderInit();
        assert(!EEPROM_StorageReady() && !mounted && !formats && !opens && !writes);
    }
    assert(EEPROM_FsFormat()==FR_TIMEOUT && !formats && !mounted);
    mountResult = FR_NO_FILESYSTEM;
    assert(EEPROM_FsFormat()==FR_OK && formats==1 && !mounted);
    mountResult = FR_OK;
    shortWrite = true;
    EEPROM_FolderInit();
    assert(!EEPROM_StorageReady() && !mounted);
    shortWrite = false;
    EEPROM_FolderInit();
    assert(EEPROM_StorageReady() && !mounted && formats==1);
    assert(system_parameters.la3_drv_preset==0x20);
}
""")
