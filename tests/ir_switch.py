"""Host smoke test. Optional arguments are exported .pst files. No device I/O."""
from pathlib import Path
import tempfile, subprocess, sys
app = Path(__file__).resolve().parents[1] / 'cp16/src/application'
eeprom = (app / 'eeprom.cc').read_text()
preset = (app / 'preset.cc').read_text()

# Exercise the compiled firmware functions with file/RTOS stand-ins.
src = r"""
#include "channel_switch.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
using namespace std;
struct FIL {vector<unsigned char> data; unsigned pos = 0;};
using UINT = unsigned;
constexpr int FR_OK = 0;
constexpr unsigned DSP_FIR_SIZE = 976;
unsigned f_size(FIL *f) { return f->data.size(); }
unsigned f_tell(FIL *f) { return f->pos; }
int f_lseek(FIL *f, unsigned pos) { f->pos = pos; return 0; }
int f_read(FIL *f, void *p, unsigned n, unsigned *br) {
    assert(f->pos <= f_size(f));
    *br = min(n, f_size(f) - f->pos);
    memcpy(p, f->data.data() + f->pos, *br);
    f->pos += *br;
    return 0;
}
namespace kgp_sdk_libc = std;
bool isPresetSwitching;
void __DMB() {}
// Also allow the optional startup and compressor fixes to be tested together.
bool audioReady = true;
using TickType_t = unsigned;
unsigned xTaskGetTickCount() {return 0;}
unsigned pdMS_TO_TICKS(unsigned ms) {return ms;}
void COMPRESSOR_Reset() {}
void FADES_Out() {}
bool FADES_isComplete() {return true;}
void FADES_In() {}
constexpr int PRESET_NAME_LENGTH = 32;
char current_preset_name[32];
uint8_t bank_pres[2];
using preset_data_t = int;
int current_preset;
struct save_data_t { int parametersData; char name[32]; };
struct ir_path_data_t { string irLinkPath, irFileName; } current_ir_link;
string loaded;
void EEPROM_LoadPreset(int, int p, save_data_t &data, ir_path_data_t &link) {
    data.parametersData = p;
    link = p == 2 ? ir_path_data_t{} : ir_path_data_t{"library", p ? "B" : "A"};
}
void EEPROM_GetPresetCabPath(int b, int p, ir_path_data_t &path) {
    assert(b == bank_pres[0] && p == bank_pres[1]);
    path = current_ir_link.irFileName.empty() ? ir_path_data_t{"local", to_string(p)} : current_ir_link;
}
void PRESET_ActivateIr(string path) { loaded = path; }
void PRESET_SetDspParameters() {}
"""
src += eeprom[eeprom.index('float convertToFloat'):eeprom.index('void init_file_info')]
src += eeprom[eeprom.index('static bool readCab'):eeprom.index('bool EEPROM_LoadIr')]
src += preset[preset.index('void PRESET_Change'):preset.index('extern ParametricEq')]
src += r"""
int main(int argc, char **argv) {
    ChannelSwitch sw;
    assert(!sw.changed(true, 1));
    assert(!sw.changed(false, 3));
    assert(!sw.changed(true, 5));
    assert(sw.changed(true, 11));
    assert(!sw.changed(false, 55));
    assert(sw.changed(false, 61));
    assert(!sw.changed(true, UINT32_MAX-3));
    assert(sw.changed(true, 2));
    const string expected[] = {"library/A","library/B","local/2"};
    for (int i = 0; i < 1000; ++i) {
        bank_pres[1] = i % 3;
        PRESET_Change();
        assert(loaded == expected[i % 3] && current_preset == i % 3 && !isPresetSwitching);
    }
    puts("1000 linked/local transitions + debounce OK");
    float taps[DSP_FIR_SIZE];
    for (int i = 1; i < argc; ++i) {
        ifstream input(argv[i], ios::binary);
        FIL file{{istreambuf_iterator<char>(input), {}}};
        assert(readCab(file, taps));
        assert(file.pos == 44 + DSP_FIR_SIZE * 3);
        for (auto v : taps) assert(isfinite(v));
        file.pos = 0;
        file.data[22] = 2;
        assert(!readCab(file, taps));
        file.pos = 0;
        file.data[22] = 1;
        file.data.resize(44 + 3 * DSP_FIR_SIZE - 1);
        assert(!readCab(file, taps));
        puts("976 taps OK, stereo and short read rejected");
    }
}
"""
with tempfile.TemporaryDirectory() as work:
    exe = Path(work) / 'test'
    subprocess.run(['g++','-std=c++17','-O2','-I',app,'-x','c++','-','-o',exe], input=src, text=True, check=True)
    inputs = []
    for arg in sys.argv[1:]:
        data = Path(arg).read_bytes().split(b'IR_DATA_CHUNK', 1)[1]
        wav = Path(work) / (Path(arg).stem + '.wav')
        wav.write_bytes(data)
        inputs.append(wav)
    subprocess.run([exe, *inputs], check=True)
