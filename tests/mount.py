from host_check import check, part
from io_mock import fat

check(fat, r"""
#define __LA3_MOD__
#include "preset.h"
#include "system.h"
#include "../libstorage/hw_AT45DB321.h"
preset_data_legacy_t default_legacy_preset{};
system_parameters_t system_parameters{};
struct DIR {};
int formats, labels, scans, statusReads;
const char volume_label[] = "LA3";
FRESULT formatResult = FR_OK, remountResult = FR_OK, labelResult = FR_OK;
FRESULT f_opendir(DIR*, const char*) {return FR_OK;}
FRESULT f_closedir(DIR*) {return FR_OK;}
FRESULT f_mkdir(const char*) {return FR_OK;}
FRESULT f_read(FIL*, void*, UINT, UINT *n) {*n=0; return FR_OK;}
FRESULT f_mkfs(const char*, int, int) {
    assert(mounted);
    ++formats;
    if (formatResult == FR_OK) mountResult = remountResult;
    return formatResult;
}
FRESULT f_setlabel(const char*) {++labels; return labelResult;}
enum { BLK_SIZE=512, BLK_COUNT=8184, RES_OK=0, RES_ERROR=1 };
int dirty=-1, unreadable=-1, badStatus=-1;
int AT45DB321_GetState() {return ++statusReads == badStatus ? 0xff : 0xbc;}
int storage_read(uint8_t *sector, int block, int count) {
    assert(count==1 && block==scans++ && block<BLK_COUNT);
    if (block==unreadable) return RES_ERROR;
    memset(sector, 0xff, BLK_SIZE);
    if (block==dirty) sector[BLK_SIZE-1]=0;
    return RES_OK;
}
""", part('../libstorage/storage.cc', 'static bool flashResponds', 'uint8_t storage_is_erased'),
       part('../libstorage/storage.cc', 'uint8_t storage_is_erased', '\n}') + '\n}',
       part('eeprom.cc', 'static bool volumeReady', 'void EEPROM_SaveSys'),
       part('eeprom.cc', 'FRESULT EEPROM_FsFormat', 'bool EEPROM_DeleteFile'), r"""
void boot(FRESULT res, bool ready=false) {
    mountResult = res;
    scans = statusReads = 0;
    EEPROM_FolderInit();
    assert(EEPROM_StorageReady()==ready && !mounted);
}
int main() {
    for(auto res : {FR_DISK_ERR, FR_NOT_READY, FR_TIMEOUT}) {
        boot(res);
        assert(!scans && !statusReads && !formats && !opens && !writes);
    }
    assert(EEPROM_FsFormat()==FR_TIMEOUT && !formats && !mounted);
    for(int block : {0, BLK_COUNT-1}) {
        dirty=block;
        boot(FR_NO_FILESYSTEM);
        assert(scans==block+1 && !formats && !opens && !writes);
    }
    dirty=-1;
    unreadable=BLK_COUNT-1;
    boot(FR_NO_FILESYSTEM);
    assert(scans==BLK_COUNT && !formats);
    unreadable=-1;
    for(int n : {1,2}) {
        badStatus=n;
        boot(FR_NO_FILESYSTEM);
        assert(!formats && !opens && !writes);
    }
    badStatus=-1;
    formatResult=FR_DISK_ERR;
    boot(FR_NO_FILESYSTEM);
    assert(formats==1 && !labels && !opens);
    formatResult=FR_OK;
    remountResult=FR_DISK_ERR;
    boot(FR_NO_FILESYSTEM);
    assert(formats==2 && !labels && !opens);
    remountResult=FR_OK;
    labelResult=FR_DISK_ERR;
    boot(FR_NO_FILESYSTEM);
    assert(formats==3 && labels==1 && !opens);
    labelResult=FR_OK;
    boot(FR_NO_FILESYSTEM,true);
    assert(scans==BLK_COUNT && formats==4 && labels==2 && opens==17);
    assert(system_parameters.la3_drv_preset==0x20);
    boot(FR_OK,true);
    assert(!scans && !statusReads && formats==4 && opens==34);
    data.clear();
    shortWrite=true;
    boot(FR_OK);
    assert(!scans && formats==4);
    mountResult=FR_NO_FILESYSTEM;
    assert(EEPROM_FsFormat()==FR_OK && formats==5 && !mounted);
}
""")
