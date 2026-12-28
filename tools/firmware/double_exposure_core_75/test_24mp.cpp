/* Full-sized host regression of the production pairing/mixer; native capture,
 * codec and files are not executed. Test both layouts and keep native input
 * pixels immutable. A 4K upsample or old size limit cannot satisfy this test. */
#define IQ4_DE_CORE_HOST74
#include "core.cpp"
#include <assert.h>
#include <stdio.h>
#include <vector>
static size_t live_bytes,peak_bytes;static bool fail_alloc;
extern "C" unsigned iq4_de_test_video74(){return 0;}
extern "C" int iq4_de_storage_eligible_on_ui_74(){return 1;}
extern "C" int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){*f=2;*p=2;*s=1;return 1;}
extern "C" int iq4_de_test_identity74(uintptr_t,uint32_t){return 1;}
extern "C" void iq4_de_test_yield74(){}
extern "C" void *iq4_de_test_alloc74(size_t n){
 if(fail_alloc)return nullptr;auto*p=(size_t*)malloc(n+sizeof(size_t));assert(p);
 *p=n;live_bytes+=n;if(live_bytes>peak_bytes)peak_bytes=live_bytes;return p+1;
}
extern "C" void iq4_de_test_free74(void*p){if(p){auto*h=(size_t*)p-1;assert(live_bytes>=*h);live_bytes-=*h;free(h);}}
extern "C" Iq4DeConfigResult74 iq4_de_config_load_74(Iq4DeConfig74*){return IQ4_DE_CONFIG_ABSENT74;}
extern "C" Iq4DeConfigResult74 iq4_de_config_save_74(const Iq4DeConfig74*){return IQ4_DE_CONFIG_OK74;}
static Iq4DeCapture74 shot(unsigned n){
 const uintptr_t node=0x10000+n*0x100;const uint8_t preview[3]={1,2,3};
 iq4_de_capture_submit_native_74(node,n);iq4_de_capture_policy_native_74(node,n,1);
 iq4_de_preview_rgb_native_74(node,preview,1,1,3);iq4_de_capture_ready_native_74(node,n);
 Iq4DeCapture74 c={};c.node=node;c.index=n;c.ticket=n;c.generation=1;c.format=2;c.jpeg_mask=2;
 snprintf(c.base,sizeof c.base,"CF%06u",n);assert(iq4_de_capture_begin_worker_74(&c));return c;
}
static void reset(){iq4_de_test_reset74();assert(!live_bytes&&!iq4_de_test_full_bytes74());
 fail_alloc=false;peak_bytes=0;assert(iq4_de_toggle_on_ui_74());assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));}
static void finish(const Iq4DeCapture74&c,bool extra=false){Iq4DeOutcome74 o={};if(extra)o={1,1,1,0,2};iq4_de_capture_end_worker_74(&c,1,&o);}
static void success(uint32_t w,uint32_t h,bool cancel_after=false){
 reset();const size_t bytes=(size_t)w*h*3;assert(bytes==72080100);
 std::vector<uint8_t> a(bytes,0),b(bytes,255);
 // Fine detail at each end survives; not a uniform fixture or resized 4K copy.
 a.front()=255;b.front()=255;a.back()=0;b.back()=0;
 auto c1=shot(1);Iq4DeDerived74 out={};
 assert(!iq4_de_capture_rgb_worker_74(&c1,a.data(),w,h,&out));assert(iq4_de_test_full_bytes74()==bytes);finish(c1);
 auto c2=shot(2);assert(iq4_de_capture_rgb_worker_74(&c2,b.data(),w,h,&out));
 assert(out.width==w&&out.height==h&&out.stride==3*w&&out.bytes==bytes&&out.rgb!=a.data()&&out.rgb!=b.data());
 assert(!strcmp(out.base,"DE000002")&&out.rgb[0]==255&&out.rgb[bytes-1]==0);
 for(size_t n=1;n<bytes-1;++n)assert(out.rgb[n]==188&&a[n]==0&&b[n]==255);
 assert(a.front()==255&&a.back()==0&&b.front()==255&&b.back()==0);
 assert(peak_bytes<=FULL_LIMIT+3); // Only ONE owned full frame, not three per pair.
 if(cancel_after){iq4_de_cancel_on_ui_74();assert(live_bytes==bytes&&out.rgb[bytes/2]==188);}
 finish(c2,true);assert(!live_bytes&&!iq4_de_test_full_bytes74());
}
static void mismatch(bool first_large){
 reset();std::vector<uint8_t> input(72080100,7);Iq4DeDerived74 out={};
 auto c1=shot(1);assert(!iq4_de_capture_rgb_worker_74(&c1,input.data(),first_large?5660:3840,first_large?4245:2880,&out));finish(c1);
 auto c2=shot(2);assert(!iq4_de_capture_rgb_worker_74(&c2,input.data(),first_large?3840:5660,first_large?2880:4245,&out));
 assert(!out.rgb);finish(c2);assert(!live_bytes&&!iq4_de_test_full_bytes74());
}
static void allocation_and_budget(){
 reset();std::vector<uint8_t> input(72080100,9);Iq4DeDerived74 out={};
 auto c1=shot(1);fail_alloc=true;assert(!iq4_de_capture_rgb_worker_74(&c1,input.data(),5660,4245,&out));finish(c1);
 assert(state.error==E_ALLOC&&!live_bytes&&!iq4_de_test_full_bytes74());
 reset();c1=shot(1);assert(!iq4_de_capture_rgb_worker_74(&c1,input.data(),5660,4245,&out));finish(c1);
 (void)shot(2); // first pair remains borrowed by its second worker
 auto c3=shot(3);assert(!iq4_de_capture_rgb_worker_74(&c3,input.data(),5660,4245,&out));
 assert(state.error==E_CAPACITY&&iq4_de_test_full_bytes74()==72080100);finish(c3);
 assert(state.error==E_CAPACITY);
 iq4_de_cancel_on_ui_74();assert(!live_bytes&&!iq4_de_test_full_bytes74());
 reset();c1=shot(1);
 assert(!iq4_de_capture_rgb_worker_74(&c1,input.data(),5660,5660,&out));
 assert(!iq4_de_capture_rgb_worker_74(&c1,input.data(),5661,4245,&out));
 assert(!iq4_de_test_full_bytes74());finish(c1);assert(!live_bytes);
}
int main(){success(5660,4245);success(4245,5660,true);mismatch(true);mismatch(false);allocation_and_budget();
 iq4_de_test_reset74();assert(!live_bytes);
 puts("PASS actual 24MP pair/mixer landscape+portrait, exact pixels, independent sources, borrowed cancellation, 4K/24MP mismatch, allocation failure and global 72080100-byte cap; host only");}
