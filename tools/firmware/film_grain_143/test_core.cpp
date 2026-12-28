/* SPDX-License-Identifier: GPL-2.0-only */
#include "grain.h"
#include "settings.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <thread>
#include <atomic>
static int fail_after=-1,cancel_after=-1,allocations;
extern "C" int iq4_grain_test_save_fail143;
extern "C" int iq4_grain_test_load_fail143;
extern "C" void *iq4_grain_test_alloc143(size_t n){++allocations;if(fail_after==0)return nullptr;if(fail_after>0)--fail_after;return malloc(n);}
static int guard(){if(cancel_after==0)return 0;if(cancel_after>0)--cancel_after;return 1;}
static uint64_t cfg(unsigned level=2,unsigned coarse=0,unsigned seed=0x713935){return (uint64_t(seed)<<32)|level|(coarse<<2);}
static int process(std::vector<uint8_t>&b,unsigned w,unsigned h,uint64_t s){return iq4_grain_rgb_143(s,b.data(),b.size(),w*3,b.data(),b.size(),w*3,w,h,guard);}
int main(){
 allocations=0;uint8_t marker=17;
 assert(iq4_grain_rgb_143(0,nullptr,0,0,&marker,1,0,0,0,nullptr)==2&&marker==17&&!allocations);
 for(unsigned w:{1u,2u,63u,257u,1025u})for(unsigned h:{1u,31u}){
  const size_t stride=w*3+13,n=stride*h;
  std::vector<uint8_t>a(n,0xa5),b(n,0x6b),c(w*h*3);
  for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w*3;++x)a[y*stride+x]=c[y*w*3+x]=uint8_t(x+y);
  const auto before=a;
  assert(iq4_grain_rgb_143(cfg(),a.data(),n,stride,b.data(),n,stride,w,h,nullptr)==1);
  assert(process(c,w,h,cfg())==1&&a==before);
  for(unsigned y=0;y<h;++y){assert(!memcmp(b.data()+y*stride,c.data()+y*w*3,w*3));for(size_t x=w*3;x<stride;++x)assert(b[y*stride+x]==0x6b);}
  assert(iq4_grain_rgb_143(cfg(),a.data(),n,stride,a.data()+1,n-1,stride,w,h,nullptr)==0&&a==before);
  assert(iq4_grain_rgb_143(cfg(),a.data(),n-14,stride,b.data(),n,stride,w,h,nullptr)==0);
 }
 for(unsigned v:{0u,255u}){std::vector<uint8_t>a(257*131*3,uint8_t(v)),before=a;assert(process(a,257,131,cfg(3))==1&&a==before);}
 const unsigned w=768,h=512;std::vector<uint8_t>base(w*h*3,128),previous=base;
 double prior=0;
 for(unsigned level=1;level<=3;++level){auto a=base;assert(process(a,w,h,cfg(level))==1);double sum=0,sq=0;
  for(size_t i=0;i<a.size();i+=3){int d=int(a[i])-128;sum+=d;sq+=d*d;assert(a[i]==a[i+1]&&a[i]==a[i+2]);assert(std::abs(d)>=std::abs(int(previous[i])-128));}
  const double mean=sum/(w*h),sd=std::sqrt(sq/(w*h)-mean*mean);assert(std::abs(mean)<0.13&&sd>prior);prior=sd;previous=a;
  printf("midtone strength%u: mean %.4f stddev %.4f\n",level,mean,sd);
 }
 auto fine=base,coarse=base;assert(process(fine,w,h,cfg(2,0))==1&&process(coarse,w,h,cfg(2,1))==1&&fine!=coarse);
 auto one=base,two=base,other=base;assert(process(one,w,h,cfg())==1&&process(two,w,h,cfg())==1&&one==two);
 assert(process(other,w,h,cfg(2,0,0x138))==1&&other!=one);
 // Equal long edges and seeds must give equal lattice coordinates.
 for(unsigned kind:{0u,1u}){
  constexpr unsigned length=5660,side=64;
  std::vector<uint8_t> wide(length*side*3,128),tall=wide;
  assert(process(wide,length,side,cfg(2,kind))==1);
  assert(process(tall,side,length,cfg(2,kind))==1);
  for(unsigned y=0;y<side;++y)
   assert(!memcmp(wide.data()+3*y*length,tall.data()+3*y*side,3*side));
 }
 // RGB differences stay exactly fixed, including saturated colors and edges.
 for(size_t i=0;i<base.size();++i)base[i]=uint8_t(i*37+i/29);
 one=base;assert(process(one,w,h,cfg(3,1))==1);
 for(size_t i=0;i<base.size();i+=3){assert(int(one[i])-one[i+1]==int(base[i])-base[i+1]);assert(int(one[i+1])-one[i+2]==int(base[i+1])-base[i+2]);}
 assert(!iq4_grain_valid_143(8)&&!iq4_grain_workspace_143(5661,10,cfg()));
 for(unsigned width:{3840u,5660u})for(unsigned coarse:{0u,1u})assert(iq4_grain_workspace_143(width,width*3/4,cfg(2,coarse))<96*1024);
 for(int failure:{0,1}){fail_after=failure;Iq4GrainPixels143 g;assert(g.prepare(cfg(),base.data(),w,h,guard)==1&&g.pixels==base.data()&&!g.owned);}fail_after=-1;
 for(int stage:{0,2,20}){cancel_after=stage;Iq4GrainPixels143 g;assert(!g.prepare(cfg(),base.data(),w,h,guard));}cancel_after=-1;
 {Iq4GrainPixels143 g;auto before=base;assert(g.prepare(cfg(),base.data(),w,h,guard)==1);const std::vector<uint8_t>result(g.pixels,g.pixels+base.size());
  assert(g.prepare(cfg(),base.data(),w,h,guard)==1&&!memcmp(g.pixels,result.data(),result.size())&&base==before);
  assert(!g.prepare(cfg(3),base.data(),w,h,guard));}
 assert(iq4_grain_store_save_143(6)==IQ4_GRAIN_STORE_OK143);
 iq4_grain_test_load_fail143=1;iq4_grain_restore_143();
 assert(!iq4_grain_set_143(0,3)&&!iq4_grain_settings_143());
 iq4_grain_test_load_fail143=0;
 iq4_grain_test_save_fail143=1;
 assert(!iq4_grain_set_143(0,3)&&!iq4_grain_settings_143());
 iq4_grain_test_save_fail143=0;
 assert(iq4_grain_set_143(0,3)&&iq4_grain_settings_143()==7);
 assert(iq4_grain_set_143(0,2)&&iq4_grain_set_143(1,1));
 const auto snap=iq4_grain_capture_143(123);assert(uint32_t(snap)==6&&snap!=iq4_grain_capture_143(124));
 iq4_grain_test_save_fail143=1;assert(!iq4_grain_set_143(0,3)&&iq4_grain_settings_143()==6);iq4_grain_test_save_fail143=0;
 std::atomic<bool>done{false};std::thread setter([&](){for(unsigned n=0;n<1000;++n)iq4_grain_set_143(0,n%4);done=true;});
 while(!done)assert(iq4_grain_valid_143(iq4_grain_capture_143(125)));setter.join();
 one=base;two=base;assert(process(one,w,h,snap)==1);assert(iq4_grain_set_143(0,0)&&!iq4_grain_capture_143(126));
 assert(process(two,w,h,snap)==1&&one==two);
 puts("PASS film grain: stride, color, seeds, monotonicity, Off, OOM, cancellation, once-per-job, immutable settings");
}
