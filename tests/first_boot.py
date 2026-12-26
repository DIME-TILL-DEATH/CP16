"""Run the boot code with the project's FatFs on a RAM disk."""
from pathlib import Path
import subprocess
import tempfile

from host_check import app, check, part

src = app.parents[2] / 'SDK_embedded/libs/fatfs/src'
storage = '../libstorage/storage.cc'
with tempfile.TemporaryDirectory() as work:
    # Preserve the 32-bit FatFs integer ABI on LP64 hosts.
    types = Path(work) / 'types.h'
    types.write_text((src / 'integer.h').read_text().replace('long', 'int'))
    flags = ['-include', types, '-I', src, '-I', app / '../include']
    objects = []
    for name in ['ff.c', 'option/ccsbcs.c']:
        obj = Path(work) / (Path(name).stem + '.o')
        subprocess.run(['gcc', *flags, '-c', src / name, '-o', obj], check=True)
        objects.append(obj)

    check(r"""
#define __LA3_MOD__
#include "preset.h"
#include "system.h"
#include "ff.h"
#include "diskio.h"
#include "../libstorage/hw_AT45DB321.h"
preset_data_legacy_t default_legacy_preset{};
system_parameters_t system_parameters{};
const char volume_label[] = "LA3";
emb_string& operator+=(emb_string& path, size_t index) {
    return path += std::to_string(index);
}
""", part(storage, '#define SIZE', 'DSTATUS storage_initialize'), r"""
BYTE disk[BLK_COUNT][BLK_SIZE];
unsigned scans, writes;
int AT45DB321_GetState() {return 0xbc;}
void* ff_memalloc(UINT n) {return malloc(n);}
void ff_memfree(void *p) {free(p);}
DSTATUS disk_initialize(BYTE) {return 0;}
DSTATUS disk_status(BYTE) {return 0;}
DRESULT disk_ioctl(BYTE, BYTE op, void* p) {
    if (op==CTRL_SYNC) return RES_OK;
    if (op==GET_SECTOR_COUNT) {*(DWORD*)p=BLK_COUNT; return RES_OK;}
    return RES_PARERR;
}
DRESULT disk_read(BYTE, BYTE* p, DWORD b, UINT n) {
    assert(b<BLK_COUNT && n<=BLK_COUNT-b);
    memcpy(p, disk[b], n*BLK_SIZE);
    return RES_OK;
}
DRESULT disk_write(BYTE, const BYTE* p, DWORD b, UINT n) {
    assert(b<BLK_COUNT && n<=BLK_COUNT-b);
    ++writes;
    memcpy(disk[b], p, n*BLK_SIZE);
    return RES_OK;
}
DRESULT storage_read(BYTE *p, DWORD b, UINT n) {
    ++scans;
    return disk_read(0,p,b,n);
}
""", part(storage, 'static bool flashResponds', 'uint8_t storage_is_erased'),
       part(storage, 'uint8_t storage_is_erased', '\n}') + '\n}',
       part('eeprom.cc', 'static bool volumeReady', 'void EEPROM_SaveSys'), r"""
int main() {
    memset(disk, 0xff, sizeof disk);
    EEPROM_FolderInit();
    assert(EEPROM_StorageReady() && scans==BLK_COUNT && writes);
    FATFS fs;
    assert(f_mount(&fs, "0:", 1)==FR_OK);
    char label[12]={};
    assert(f_getlabel("0:", label, nullptr)==FR_OK && !strcmp(label,volume_label));
    FILINFO info{};
    assert(f_stat("/system.pan",&info)==FR_OK);
    assert(f_stat("/ir_library",&info)==FR_OK && (info.fattrib & AM_DIR));
    for (int i=0; i<16; ++i) {
        char path[64];
        snprintf(path,sizeof path,"/Bank_%d/Preset_%d/preset.pan",i/4,i%4);
        assert(f_stat(path,&info)==FR_OK && info.fsize==sizeof(default_legacy_preset));
    }
    assert(f_mount(nullptr, "0:", 0)==FR_OK);
    scans=writes=0;
    EEPROM_FolderInit();
    assert(EEPROM_StorageReady() && !scans && !writes);
    // Erase the MBR only. The FAT and user files still exist.
    memset(disk[0],0xff,BLK_SIZE);
    EEPROM_FolderInit();
    assert(!EEPROM_StorageReady() && scans>1 && !writes);
}
""", flags=[*flags, *objects])
