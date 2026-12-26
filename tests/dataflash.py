from host_check import check, part

driver = '../libstorage/AT45DB321.cc'
check(r"""
#include "../libstorage/hw_AT45DB321.h"
#define __PANGEA_MINI_REV2__
int flash_spi, stuck, calls, status;
bool selected;
#define AT45DB321_CS0 selected=true
#define AT45DB321_CS1 selected=false
enum {SPI_I2S_FLAG_TXE=1, SPI_I2S_FLAG_RXNE=2};
bool SPI_I2S_GetFlagStatus(int, int flag) {++calls; return stuck != flag;}
void SPI_I2S_SendData(int, uint16_t) {assert(selected);}
uint16_t SPI_I2S_ReceiveData(int) {return status;}
enum DRESULT {RES_OK,RES_NOTRDY,RES_ERROR,RES_PARERR};
#define BLK_COUNT 8184
#define BLK_SIZE 512
""", part(driver, 'static bool fault', 'void AT45DB321_Init'),
       part(driver, 'uint16_t AT45DB321_GetState', 'void AT45DB321_SectorProtectionDi'),
       part('../libstorage/storage.cc','static bool validRange','DRESULT storage_ioctl'), r"""
int main() {
    uint8_t buf[512];
    status=0xbc;
    assert(storage_read(buf,8183,1)==RES_OK && !selected);
    assert(storage_write(buf,0,1)==RES_OK && !selected);
    assert(storage_write(buf,8183,2)==RES_PARERR && storage_read(buf,0,0)==RES_PARERR);
    for(int n : {1,2,3,4}) {
        fault=false;
        calls=0;
        stuck=n;
        status=n==4 ? 0xff : 0;
        assert(storage_read(buf,0,1)==RES_ERROR && fault && !selected);
        assert(calls>0 && calls<=300000);
        int before=calls;
        assert(storage_write(buf,0,1)==RES_NOTRDY && calls==before);
    }
}
""")
