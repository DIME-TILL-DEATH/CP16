from host_check import check, part
from io_mock import queue, fat

check(queue, fat, r"""
struct TReadLine {void SendString(const char*) {}};
#define msg_console(...) ((void)0)
const char* f_err2str(FRESULT) {return "";}
bool published;
FRESULT f_rename(const char*, const char*) {published=true; return FR_OK;}
FRESULT f_unlink(const char*) {data.clear(); return FR_OK;}
""", part('eeprom.cc','static FRESULT receiveFirmware','void EEPROM_LoadPreset'), r"""
bool upload(const char *stream) {
    input=stream;
    published=false;
    TReadLine rl;
    std::string err;
    bool ok=EEPROM_ConsoleWriteFile(err,&rl,"0:/firmware");
    assert(!mounted && ok==published);
    return ok;
}
int main() {
    const char* good="3\nabc1\nd0\n0\n0\n0\n";
    for(auto s : {"","5\nabc","2049\n","0\n0\n0\n0\n","abc\n","1\na0\n0\n"})
        assert(!upload(s));
    shortWrite=true;
    assert(!upload(good));
    shortWrite=false;
    failClose=true;
    assert(!upload(good));
    failClose=false;
    assert(upload(good) && data=="abcd");
    assert(upload("\n1\nx0\n0\n0\n0\n") && data=="x");
}
""")
