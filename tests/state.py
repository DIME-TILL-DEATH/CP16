from host_check import check, part
from io_mock import queue

check(queue, r"""
#include "preset.h"
preset_data_t current_preset{};
bool isPresetSwitching;
unsigned applied;
void PRESET_SetDspParameters() {assert(isPresetSwitching); ++applied;}
""", part('comm_handlers.cc','static int hexDigit','static void mconfig_comm_handler'), r"""
int main() {
    input="01020304060800000000\r";
    assert(applyPresetFrame(Frame::Modules));
    assert(current_preset.modules_order[3] == IR && applied == 1 && !isPresetSwitching);
    input="4241\n";
    assert(applyPresetFrame(Frame::Reverb));
    assert(current_preset.reverb_config[0] == DELAY);
    for(auto line : {"0", "00\n", "xxxxy\n", "ff00\n", "4201\n", "00000\n"}) {
        input=line;
        assert(!applyPresetFrame(Frame::Reverb));
        assert(applied == 2 && current_preset.reverb_config[0] == DELAY);
    }
    input=std::string(sizeof(current_preset)*2,'0')+"\n";
    assert(applyPresetFrame(Frame::Preset));
    assert(applied == 3 && current_preset.modules_order[3] == BYPASS);
    for(auto line : {"Ff","0g","09"}) {
        input=line+std::string(sizeof(current_preset)*2-2,'0')+"\n";
        assert(!applyPresetFrame(Frame::Preset));
    }
    isPresetSwitching=true;
    input="0040\n";
    assert(!applyPresetFrame(Frame::Reverb) && isPresetSwitching && applied==3);
}
""")
