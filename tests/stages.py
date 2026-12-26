from host_check import app, check, part

phaser = (app / 'processing/phaser.cc').read_text()
check(r"""
#include "processing/sound_processing.h"
#include "processing/phaser.h"
processing_func_ptr processing_library[NUM_MONO_MODULE_TYPES];
processing_func_ptr processing_stage[MAX_PROCESSING_STAGES];
void bypass(float*,float*) {}
void ir(float*,float*) {}
float fast_powf(float a,float b) {return powf(a,b);}
""", part('processing/sound_processing.cc','bool DSP_set_module_to_processing_stage','void DSP_config_reverb_section'),
       part('processing/phaser.cc','float __CCM_BSS__ phaser_mem','void PHASER_Process'),
       phaser[phaser.index('void PHASER_SetParameters('):], r"""
int main() {
    processing_library[BYPASS]=bypass;
    processing_library[IR]=ir;
    for(int i=0; i<256; ++i) {
        assert(DSP_set_module_to_processing_stage(IR,i) == (i<MAX_PROCESSING_STAGES));
        if(i<MAX_PROCESSING_STAGES) assert(processing_stage[i]==ir);
        assert(!DSP_set_module_to_processing_stage(ER_STEREO,i));
        if(i<MAX_PROCESSING_STAGES) assert(processing_stage[i]==bypass);
    }
    assert(!DSP_set_module_to_processing_stage(PS,1));
    for(unsigned i=0; i<256; ++i) {
        PHASER_SetParameters(PHASER_STAGES,i);
        assert(phas_type==(i==0 ? 3 : (i==1 ? 5 : 7)));
    }
}
""")
