from host_check import check, part
irq = part('processing/sound_processing.cc','extern "C" void DMA1_Stream3_IRQHandler()', '//=============================Processing functions')
assert 'FromISR' not in irq and 'clipPending = true;' in irq
check(r"""
struct TReadLine {};
volatile bool clipPending;
int reports;
void clip_comm_handler(TReadLine*, void*, int) { ++reports; }
""",part('comm_handlers.cc','void pollAudioEvents','static void la3map_command_handler'),r"""
int main() {
    pollAudioEvents(nullptr);
    assert(reports == 0);
    clipPending = true;
    pollAudioEvents(nullptr);
    pollAudioEvents(nullptr);
    assert(reports == 1 && !clipPending);
}
""")
