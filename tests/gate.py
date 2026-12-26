from host_check import check

check(r"""
#include "processing/compressor.cc"
int main() {
    GATE_ChangePreset();
    GATE_SetParameter(24u<<8);
    GATE_SetParameter(1);
    for (unsigned i=0; i<48000; ++i) {
        float gain=GATE_Out(1.05f*t_level*sinf(2.0f*M_PI*82.4f*i/48000.0f));
        assert(gain>=0 && gain<=1);
        if(i>=1000) assert(gain==1);
    }
    for(int i=0; i<5500; ++i) GATE_Out(0);
    assert(gate==0);
    for(int i=0; i<50; ++i) GATE_Out(0.5f);
    assert(gate==1);
    for(int i=0; i<576; ++i) assert(GATE_Out(0)==1);
    assert(GATE_Out(0)<1);
    GATE_Reset();
    assert(gate==0 && GATE_Out(0)==0);
}
""")
