from host_check import check, part

check(r"""
#include "periphery/gpio.h"
int main() {
    GPIO_SetTestPin();
    GPIO_ResetTestPin();
}
""")
check(r"""
#define CP16_PB7_TIMING
#include "periphery/gpio.h"
int GPIOB,GPIO_Pin_7;
bool key=false;
void GPIO_SetBits(int,int) {key=true;}
void GPIO_ResetBits(int,int) {key=false;}
""",part("periphery/gpio.cc","void GPIO_SetTestPin()", "#endif"),
       "void run(bool stop) {",part("processing/sound_processing.cc",
       "struct TimingPulse","uint8_t dma_ht_fl"),r"""
    assert(key);
    if(stop) return;
}
int main() {run(true); assert(!key); run(false); assert(!key);}
""")
