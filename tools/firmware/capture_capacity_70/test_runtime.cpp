#include "capacity.h"
#include "../double_exposure_74/core.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>
#include <fstream>
#include <stdexcept>

struct Region{uintptr_t p;size_t n;};
static std::vector<unsigned char> stock;
static std::vector<Region> regions;
static unsigned char info[0x100],context[0x200],camera[0x2600],vm[0x400],sd[0x1400],xqd[0x1400];
static uint32_t output=1,mode=0,native=1000,presence=2,size_choice;
static uint64_t free_bytes[2]={UINT64_C(64)<<30,UINT64_C(128)<<30};
static unsigned de_enabled,de_save,de_busy,de_pending,read_failed,flip_free,free_reads,throw_call,refreshes,native_gets;
static unsigned size_unavailable,size_flip,size_reads;
static uintptr_t e0(){return (uintptr_t)camera+0x2480;}
template<typename T>static void put(uintptr_t p,T v){memcpy((void*)p,&v,sizeof v);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
 if(read_failed)return 0;
 if(p>=0x400000&&p+n<=0x400000+stock.size()){memcpy(out,stock.data()+p-0x400000,n);return 1;}
 for(auto r:regions)if(p>=r.p&&n<=r.n&&p-r.p<=r.n-n){memcpy(out,(void*)p,n);return 1;}
 return 0;
}
extern "C" int iq4_stock_storage_capture_format_55(uint32_t*out){*out=output;return 1;}
extern "C" int iq4_stock_jpeg_extended_size_get_02(uint32_t*out){
 ++size_reads;if(size_unavailable)return 0;
 *out=size_flip&&size_reads>1?1u:size_choice;return 1;
}
extern "C" int iq4_capacity_storage_binding_70(uintptr_t*a,uintptr_t*b,uintptr_t*c){*a=(uintptr_t)vm;*b=(uintptr_t)sd;*c=(uintptr_t)xqd;return 1;}
extern "C" int iq4_de_view_74(Iq4DeView74*v){if(de_busy)return 0;memset(v,0,sizeof *v);v->enabled=de_enabled;v->save=de_save;return 1;}
extern "C" int iq4_de_capacity_view_157(Iq4DeView74*v,uint32_t*pending){
 *pending=de_pending;return iq4_de_view_74(v);
}
extern "C" uintptr_t iq4_capacity_test_call_70(uintptr_t fn,uintptr_t a){
 if(throw_call&&a!=e0())throw std::runtime_error("fixture native throw");
 if(fn==0x414b28){if(a==e0()){++native_gets;return native;}if(a==(uintptr_t)camera+0x22c0)return UINT64_C(180)<<20;if(a==(uintptr_t)camera+0x23a0)return UINT64_C(320)<<20;}
 if(fn==0x495448){assert(a==(uintptr_t)vm+0x1d8);return mode;}
 if(fn==0x41497c){if(a==(uintptr_t)sd+0x468)return presence&1;if(a==(uintptr_t)xqd+0x468)return !!(presence&2);}
 if(fn==0x525034){if(a==(uintptr_t)sd+0xdc8)return free_bytes[0];if(a==(uintptr_t)xqd+0xdc8){++free_reads;return free_bytes[1]-(flip_free&&free_reads>1?1:0);}}
 if(fn==0x55c688){assert(a==(uintptr_t)info);++refreshes;uint32_t n=iq4_capacity_read_ui_70(e0(),a);put(a+0xec,n);return 0;}
 assert(!"unexpected native fixture call");return 0;
}
static uint32_t run(){native_gets=free_reads=size_reads=0;uint32_t n=iq4_capacity_read_ui_70(e0(),(uintptr_t)info);assert(native_gets==1);return n;}
int main(int argc,char**argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);stock.assign(std::istreambuf_iterator<char>(f),{});assert(stock.size()==11874544);
 for(auto r:{Region{(uintptr_t)info,sizeof info},Region{(uintptr_t)context,sizeof context},Region{(uintptr_t)camera,sizeof camera},Region{(uintptr_t)vm,sizeof vm},Region{(uintptr_t)sd,sizeof sd},Region{(uintptr_t)xqd,sizeof xqd}})regions.push_back(r);
 put((uintptr_t)info,(uintptr_t)0xbaa610);put((uintptr_t)info+0x28,(uintptr_t)context);put((uintptr_t)context+0x20,(uintptr_t)camera);
 for(auto off:{0x22c0,0x23a0,0x2480})put((uintptr_t)camera+off,(uintptr_t)0x9f1c50);
 put((uintptr_t)vm,(uintptr_t)0xbbd068);put((uintptr_t)vm+0x1c8,(uintptr_t)sd+8);put((uintptr_t)vm+0x1c0,(uintptr_t)xqd+8);
 put((uintptr_t)sd,(uintptr_t)0xbca228);put((uintptr_t)xqd,(uintptr_t)0xbca228);sd[0x13f3]=4;xqd[0x13f3]=2;
 /* Disable mutation fixture for normal snapshots. */
 flip_free=1;uint32_t no_sample=run();
 /* The first read above exercised an explicit racing free-space snapshot. */
 assert(no_sample==native);flip_free=0;
 uint32_t conservative=run();assert(conservative>native);
 output=0;assert(run()==native);output=1;
 iq4_capacity_observe_jpeg_70(8u<<20);uint32_t adapted=run();assert(adapted>conservative);
 iq4_capacity_observe_jpeg_70(4u<<20);assert(run()==adapted);
 /* Only active 4K/24MP selections have observed maxima. Retired8K and
  * unknown/racing snapshots cannot contaminate either active bucket. */
 size_choice=1;assert(run()==conservative);
 iq4_capacity_observe_jpeg_70(90u<<20);assert(run()==conservative);
 size_choice=0;assert(run()==adapted);
 size_unavailable=1;assert(run()==conservative);iq4_capacity_observe_jpeg_70(90u<<20);
 size_unavailable=0;assert(run()==adapted);size_choice=1;assert(run()==conservative);size_choice=0;
 size_flip=1;assert(run()==native);size_flip=0;
 size_choice=2;assert(run()==conservative);
 iq4_capacity_observe_jpeg_70(16u<<20);uint32_t twenty_four=run();
 assert(twenty_four>conservative&&twenty_four<adapted);
 iq4_capacity_observe_jpeg_70(8u<<20);assert(run()==twenty_four);
 size_choice=1;assert(run()==conservative);size_choice=0;assert(run()==adapted);
 size_choice=3;assert(run()==conservative);iq4_capacity_observe_jpeg_70(90u<<20);
 size_choice=2;assert(run()==twenty_four);size_choice=0;assert(run()==adapted);
 de_enabled=de_save=1;uint32_t paired=run();assert(paired<adapted);de_enabled=de_save=0;
 de_busy=1;assert(run()<paired);
 free_bytes[1]=(UINT64_C(363)<<20)+(UINT64_C(1)<<19);assert(!run());
 de_busy=0;mode=1;output=2;native=11;de_enabled=1;
 // Even after Save is turned off, the first shot's frozen choice may
 // still require space for one more composite.
 for(unsigned choice:{0u,2u}){
  size_choice=choice;free_bytes[1]=uint64_t(choice?2451:2291)<<20;
  de_pending=1;assert(run()==9);
  de_pending=0;assert(run()==10);
 }
 de_enabled=0;mode=0;output=1;size_choice=0;free_bytes[1]=UINT64_C(128)<<30;
 native=0;assert(!run());native=1000;
 output=2;assert(run()<native);output=1;
 mode=5;presence=3;assert(run()<adapted);mode=0;presence=2;
 free_bytes[1]=UINT64_C(320)<<20;assert(!run());free_bytes[1]=UINT64_C(128)<<30;
 throw_call=1;assert(run()==native);throw_call=0;
 read_failed=1;assert(run()==native);read_failed=0;
 free_reads=0;iq4_capacity_ui_refresh_70();assert(refreshes==1);uint32_t refreshed;memcpy(&refreshed,info+0xec,4);assert(refreshed==adapted);
 puts("PASS actual capacity runtime: independent 4K/24MP observed budgets and retired8K rejection, unknown-size ceiling, rejected racing snapshots, original getter once, RAW staging and immediate widget refresh");return 0;
}
