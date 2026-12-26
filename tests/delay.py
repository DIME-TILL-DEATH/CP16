from host_check import check

check(r"""
#include "processing/delay.cc"
preset_data_t current_preset{};
int main() {
    current_preset.delay.on = true;
    DELAY_Init();
    for (unsigned ms : {0U,1U,500U,501U,0xffffffffU}) {
        for(auto &x : del_buf) x=123;
        del_p=11999;
        DELAY_SetParameters(DELAY_TIME,ms);
        for(auto x : del_buf) assert(x==0);
        assert(del_p==0 && del_p1==(ms<=1 ? 24 : 12000));
        float a=0, b=0;
        for(int i=0;i<24002;++i) DELAY_Process(&a,&b,&a,&b);
        assert(del_p>=0 && del_p<del_p1);
    }
}
""")
