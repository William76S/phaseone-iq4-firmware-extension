/* Controlled host services only; no native firmware addresses are executed. */
#define main runtime_fixture_main
#include "test_runtime.cpp"
#undef main

int main(){
    reset();write<unsigned char>(iface+0x6ac,0xa5);
    iq4_standby_set_mode_96(1);periodic_queue=true;
    iq4_standby_interface_wait_96((void*)iface,0);
    printf("mode=%u phase=%u requests=%u cache=%u extended=%u xt=%u\n",
        mode,transaction,remote_starts,byte(iface+0x6ac),byte(lv+0x868),byte(sequence+0xe18));
    return remote_starts==1&&transaction==1&&mode==1&&byte(iface+0x6ac)==0xa5?0:42;
}
