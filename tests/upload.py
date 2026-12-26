from host_check import check, part
from io_mock import queue, fat

check(queue, fat, r"""
FRESULT f_lseek(FIL *f, unsigned pos) {f->offset=pos; return FR_OK;}
DWORD f_tell(FIL *f) {return f->offset;}
FRESULT f_truncate(FIL *f) {data.resize(f->offset); return FR_OK;}
""", part('comm_handlers.cc','static emb_string uploadingIrPath','uint16_t getDataPartFromStream'), r"""
int main() {
    unsigned n;
    assert(CommandInput::size("512",512,n) && n==512);
    for(auto s : {"513","-1","12x","","999999999999999"})
        assert(!CommandInput::size(s,512,n));
    data="old cab data";
    assert(!writeIrPart("x",1));
    input="cab.wav\n/Bank_0/\n";
    assert(beginIrUpload() && data=="old cab data" && !mounted);
    assert(!writeIrPart("x",0) && !writeIrPart("x",513));
    assert(writeIrPart("abc",3) && writeIrPart("d",1) && data=="abcd" && !mounted);
    shortWrite=true;
    assert(!writeIrPart("ee",2) && !mounted && uploadOffset==4);
    input=std::string(128,'a')+"\n/\n";
    assert(!beginIrUpload() && !uploadingIrPath.length());
    char bytes[8];
    input="abc";
    assert(!CommandInput::bytes(bytes,4));
}
""")
