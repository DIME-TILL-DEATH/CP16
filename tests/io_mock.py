queue = r"""
struct TQueue {enum Result {qrrPass, empty};};
#define pdMS_TO_TICKS(x) (x)
std::string input;
struct Queue {
    TQueue::Result ReadFromInputBuff(char *p, unsigned wait) {
        assert(wait == 3000);
        if(input.empty()) return TQueue::empty;
        *p = input.front();
        input.erase(0, 1);
        return TQueue::qrrPass;
    }
} queue;
auto *ConsoleTask = &queue;
#include "command_input.h"
"""
fat = r"""
using UINT = unsigned;
using DWORD = uint32_t;
enum FRESULT { FR_OK, FR_NO_FILESYSTEM, FR_DISK_ERR, FR_NO_PATH, FR_NO_FILE,
               FR_TIMEOUT, FR_NOT_READY, FR_INVALID_PARAMETER };
enum { FA_READ=1, FA_WRITE=2, FA_OPEN_ALWAYS=4, FA_OPEN_EXISTING=0, FA_CREATE_ALWAYS=8 };
struct FIL { unsigned offset = 0; };
struct FATFS {};
bool mounted = false, failClose = false, shortWrite = false;
std::string data;
int opens = 0, writes = 0;
FRESULT mountResult = FR_OK;
FRESULT f_mount(FATFS *f, const char*, int) {
    mounted = f;
    return f ? mountResult : FR_OK;
}
FRESULT f_open(FIL*, const char*, int mode) {
    assert(mounted);
    ++opens;
    if (mode & FA_CREATE_ALWAYS) data.clear();
    return FR_OK;
}
FRESULT f_close(FIL*) {return failClose ? FR_DISK_ERR : FR_OK;}
FRESULT f_sync(FIL*) {return FR_OK;}
FRESULT f_write(FIL *f, const void *buf, unsigned n, UINT *written) {
    assert(mounted && written);
    ++writes;
    *written = n - shortWrite;
    data.replace(f->offset, *written, static_cast<const char*>(buf), *written);
    f->offset += *written;
    return FR_OK;
}
unsigned f_size(FIL*) {return data.size();}
"""
