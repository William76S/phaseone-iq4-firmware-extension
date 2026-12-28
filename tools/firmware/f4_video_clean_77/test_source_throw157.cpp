extern "C" {
extern int mode,locks;
void iq4_f4_test_original_queue_lock_05(void*){ ++locks; if(mode==1)throw 1; }
}
