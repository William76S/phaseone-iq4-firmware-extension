
#include <cassert>
#define IQ4_NEW_RAW_TEST
#include "../jpeg_only_retire_75/receipt.cpp"
void receipt_lock157(){assert(enter());}void receipt_unlock157(){leave();}
unsigned receipt_state157(uint64_t n){auto*e=bySerial(n);return e?e->state:0;}
unsigned receipt_scheduled157(uint64_t n){auto*e=bySerial(n);return e?e->sd_scheduled:0;}
extern "C" unsigned iq4_pc_config_91(){return 0;}
extern "C" void iq4_tether_admit_114(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uint32_t,const Iq4NewRawPolicy55*,const Iq4PcCapture91*,uint32_t,uint64_t){}
extern "C" uint64_t iq4_tether_admit_owned_157(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uint32_t,const Iq4NewRawPolicy55*,const Iq4PcCapture91*,uint32_t,uint64_t,uint64_t){return 0;}
extern "C" void iq4_tether_cancel_157(uintptr_t,uint64_t){}
extern "C" void iq4_tether_invalidate_97(uintptr_t){}
extern "C" void iq4_de_capture_submit_native_74(uintptr_t,uint32_t){}
extern "C" void iq4_de_capture_invalidated_native_74(uintptr_t){}
extern "C" void iq4_de_capture_policy_native_74(uintptr_t,uint32_t,unsigned){}
extern "C" void iq4_standby_raw_queued_96(uintptr_t,uint32_t){}
extern "C" unsigned iq4_new_raw_original_enqueue_55(void*,void*){return 1;}
extern "C" void iq4_new_raw_original_node_event_55(void*){}
extern "C" void iq4_new_raw_original_refs_55(void*,void*,uint8_t){}
extern "C" unsigned iq4_new_raw_original_route_done_110(void*,void*){return 1;}
extern "C" void iq4_new_raw_original_backup_enqueue_55(void*,uint32_t){}
extern "C" int*iq4_new_raw_errno_55(){return &errno;}
extern "C" long iq4_new_raw_syscall_55(long,...){assert(false);return -1;}
extern "C" int iq4_new_raw_original_open_55(const char*,int,unsigned){assert(false);return -1;}
extern "C" bool iq4_new_raw_original_writer_close_55(void*){return false;}
extern "C" bool iq4_new_raw_original_file_close_55(void*){return false;}
extern "C" void iq4_new_raw_original_file_dtor_55(void*){}
extern "C" bool iq4_new_raw_original_xqd_store_55(void*,void*,const char*){return false;}
extern "C" bool iq4_new_raw_original_sd_store_55(void*,void*,void*,void*,void*,void*,const char*){return false;}
