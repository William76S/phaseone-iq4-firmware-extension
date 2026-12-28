/* SPDX-License-Identifier: GPL-2.0-only */
#include "glow.h"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <thread>
#include <atomic>
#include <cstdio>
static int fail_after=-1,allocations=0,cancel_after=-1;
extern "C" void* iq4_glow_test_alloc142(size_t n){
 ++allocations;if(fail_after==0)return nullptr;if(fail_after>0)--fail_after;return malloc(n);
}
static int guard(){if(cancel_after==0)return 0;if(cancel_after>0)--cancel_after;return 1;}
static constexpr uint32_t red=0x55,bloom=0x56;
static int run(std::vector<unsigned char>&a,uint32_t w,uint32_t h,uint32_t cfg=red,unsigned v=3){
 return iq4_glow_rgb_142(cfg,a.data(),a.size(),w*3,a.data(),a.size(),w*3,w,h,v,guard);
}
static void rotation157(unsigned w,unsigned h,unsigned cfg){
 std::vector<uint8_t>a(size_t(w)*h*3,11),b(a.size());
 for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
  const size_t i=3*(size_t(y)*w+x),j=3*(size_t(w-1-x)*h+y);
  if(x+1==w||y==1||((x*131u+y*31u)%401u)==0){
   a[i]=255;a[i+1]=uint8_t(y);a[i+2]=uint8_t(x);
  }
  memcpy(b.data()+j,a.data()+i,3);
 }
 assert(run(a,w,h,cfg)==1&&run(b,h,w,cfg)==1);
 for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x)for(unsigned c=0;c<3;++c){
  const int diff=int(a[3*(size_t(y)*w+x)+c])-int(b[3*(size_t(w-1-x)*h+y)+c]);
  assert(diff>=-2&&diff<=2);
 }
}
int main(){
 // A color-only filament at an otherwise blank band boundary must
 // survive sparse processing, even on an odd source row.
 for(unsigned width:{2051u,4099u,5660u,4245u})for(unsigned channel:{1u,2u}){
  const unsigned height=width>4100?131:130;
  for(unsigned x=1151;x<=1153;++x){
   std::vector<uint8_t> pixels(width*height*3,0);
   for(unsigned y=1;y<height;y+=2)pixels[3*(y*width+x)+channel]=255;
   const auto original=pixels;
   assert(run(pixels,width,height,0x52)==1&&pixels!=original);
   for(size_t i=0;i<pixels.size();++i)
    assert(i%3==channel?pixels[i]>=original[i]:pixels[i]==0);
  }
 }
 for(unsigned cfg:{red,bloom}){
  rotation157(1025,63,cfg);rotation157(2049,1031,cfg);
  rotation157(3840,2880,cfg);rotation157(5660,4245,cfg);
 }
 {unsigned char marker=17;allocations=0;assert(iq4_glow_rgb_142(0,nullptr,0,0,&marker,1,0,0,0,2,nullptr)==2&&marker==17&&!allocations);}
 for(unsigned w:{1u,2u,63u,65u,1025u}){unsigned h=53;size_t stride=w*3+7;
  std::vector<unsigned char>a(stride*h,0xa5),out(a.size(),0x6b);
  for(unsigned y=0;y<h;++y)memset(a.data()+y*stride,0,w*3);
  assert(iq4_glow_rgb_142(red,a.data(),a.size(),stride,out.data(),out.size(),stride,w,h,2,nullptr)==2);
  for(auto x:out)assert(x==0x6b);
  for(unsigned y=0;y<h;++y)memset(a.data()+y*stride,255,w*3);
  assert(iq4_glow_rgb_142(red,a.data(),a.size(),stride,out.data(),out.size(),stride,w,h,2,nullptr)==1);
  for(unsigned y=0;y<h;++y){for(unsigned x=0;x<w*3;++x)assert(out[y*stride+x]==255);for(size_t x=w*3;x<stride;++x)assert(out[y*stride+x]==0x6b);}
  assert(iq4_glow_rgb_142(red,a.data(),a.size(),stride,a.data()+1,a.size()-1,stride,w,h,2,nullptr)==0);
 }
 const unsigned w=2050,h=256;std::vector<unsigned char>a(w*h*3,0);
 // Odd-position filament vanishes under the original step-two extraction.
 for(unsigned y=1;y<h;y+=2)for(unsigned x=999;x<1000;++x)memset(a.data()+(y*w+x)*3,255,3);
 auto before=a,reference=a,full=a;
 assert(run(reference,w,h,red,0)==2&&reference==before);
 assert(run(full,w,h,red,2)==1&&full!=before);
 for(size_t i=0;i<a.size();++i)assert(full[i]>=before[i]);
 for(unsigned channel=0;channel<3;++channel){std::vector<unsigned char>b(256*256*3);
  for(unsigned y=110;y<146;++y)for(unsigned x=110;x<146;++x)b[(y*256+x)*3+channel]=255;
  assert(run(b,256,256,bloom)==1);
  uint64_t energy=0;for(size_t i=0;i<b.size();++i){if(i%3!=channel)assert(!b[i]);else energy+=b[i];}
  assert(energy>uint64_t(36*36*255));
 }
 // Brightness/strength monotonicity and unchanged white cores.
 uint64_t last=0;
 for(unsigned value=210;value<=255;++value){std::vector<unsigned char>b(128*128*3);
  for(unsigned y=48;y<80;++y)for(unsigned x=48;x<80;++x)memset(b.data()+(y*128+x)*3,value,3);
  auto in=b;int r=run(b,128,128);assert(r==1||r==2);
  uint64_t e=0;for(size_t i=0;i<b.size();++i){assert(b[i]>=in[i]);e+=b[i]-in[i];}
  // White saturation reduces core headroom; compare only outside the source.
  e=0;for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x)if(y<48||y>=80||x<48||x>=80)e+=b[(y*128+x)*3];
  assert(e>=last);last=e;
 }
 auto make=[](){std::vector<unsigned char>b(256*256*3,12);for(unsigned y=110;y<145;++y)for(unsigned x=110;x<145;++x)memset(b.data()+(y*256+x)*3,255,3);return b;};
 auto src=make();
 for(int allocation=0;allocation<2;++allocation){fail_after=allocation;Iq4GlowPixels142 p;
  assert(p.prepare(red,src.data(),256,256,guard)==1&&p.pixels==src.data()&&src==make());}
 fail_after=-1;
 {Iq4GlowPixels142 p;assert(p.prepare(red,src.data(),256,256,guard)==1);auto result=std::vector<unsigned char>(p.pixels,p.pixels+src.size());
  assert(p.prepare(red,src.data(),256,256,guard)==1&&!memcmp(p.pixels,result.data(),result.size()));
  assert(!p.prepare(bloom,src.data(),256,256,guard));assert(src==make());}
 for(int stage:{0,4,20,360}){cancel_after=stage;Iq4GlowPixels142 p;assert(!p.prepare(red,src.data(),256,256,guard));assert(src==make());}cancel_after=-1;
 // A captured scalar stays valid while the UI changes every field concurrently.
 iq4_glow_set_142(0,1);const auto captured=iq4_glow_capture_142();
 std::atomic<bool>done{false};std::thread setter([&](){for(unsigned n=0;n<10000;++n)iq4_glow_set_142(n%4,n%3);done=true;});
 while(!done){assert(iq4_glow_valid_142(iq4_glow_settings_142()));}
 setter.join();auto one=src,two=src;assert(run(one,256,256,captured)==1);iq4_glow_set_142(0,0);assert(run(two,256,256,captured)==1&&one==two);
 assert(iq4_glow_workspace_142(5660,4245,bloom)<4*1024*1024);
 puts("halation: stride, off, white, tiny lights, color, monotonicity, allocation, cancellation, once-per-job and snapshot tests passed");
}
