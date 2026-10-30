/* SPDX-License-Identifier: GPL-2.0-only
 * Derived from Maxwooow/Ricoh-GRMod halation.c / halation.ts at
 * 12c58a5d26f4fe045ada8bc926726c2c83012b4e. Modified 2026-10-23 for IQ4:
 * RGB24, immutable job parameters, complete-area extraction, Q16 precision,
 * explicit strides/spans, cancellation, bounded allocation and private output.
 */
#include "glow.h"
#include "tables.inc"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifdef IQ4_GLOW_HOST142
extern "C" void* iq4_glow_test_alloc142(size_t);
#endif

namespace {
constexpr uint64_t max_pixels=24026700;
struct Shape {uint32_t w,h,s,f,sw,sh,channels;size_t n,bytes;};
bool shape(uint32_t w,uint32_t h,uint32_t mode,Shape&z){
 if(!w||!h||w>8192||h>8192||uint64_t(w)*h>max_pixels||mode>2)return false;
 z={};z.w=w;z.h=h;z.f=1;z.channels=mode==2?3u:1u;
 // Ceiling dimensions enforce a real <=1024 bound, including partial blocks.
 while((w+z.f-1)/z.f>1024||(h+z.f-1)/z.f>1024){++z.s;z.f<<=1;}
 z.sw=(w+z.f-1)>>z.s;z.sh=(h+z.f-1)>>z.s;z.n=size_t(z.sw)*z.sh;
 z.bytes=(z.channels+1)*z.n*2 + (z.sw>z.sh?z.sw:z.sh)*2
        + z.channels*z.sw*2 + z.channels*z.sw*4 + 8;
 return true;
}
bool span(const uint8_t*p,size_t n,size_t stride,uint32_t w,uint32_t h,size_t&used){
 if(!p||stride<size_t(w)*3||stride>SIZE_MAX/h)return false;
 used=(h-1)*stride+size_t(w)*3;
 return n>=used&&uintptr_t(p)<=UINTPTR_MAX-used;
}
bool go(int(*f)()){return !f||f()!=0;}
uint32_t edge(int x,uint32_t n){return x<0?0u:uint32_t(x)>=n?n-1:uint32_t(x);}
void box(uint16_t*v,uint32_t n,uint32_t step,uint32_t r,uint16_t*tmp,bool precise){
 if(n<2)return;
 for(uint32_t i=0;i<n;++i)tmp[i]=v[size_t(i)*step];
 uint32_t sum=0,d=2*r+1,recip=65536/d;
 for(int i=-int(r);i<=int(r);++i)sum+=tmp[edge(i,n)];
 for(uint32_t i=0;i<n;++i){
  v[size_t(i)*step]=uint16_t(precise?(sum+d/2)/d:(sum*recip)>>16);
  sum-=tmp[edge(int(i)-int(r),n)];sum+=tmp[edge(int(i+r+1),n)];
 }
}
bool spread(uint16_t*m,const Shape&z,uint32_t rad,uint16_t*tmp,bool precise,int(*guard)()){
 // Long-edge-relative size preserves the same physical glow after 90deg rotation.
 const uint32_t scale=z.sw>z.sh?z.sw:z.sh;
 uint32_t r=(rad*scale+2048)>>12;if(!r)return true;if(r>200)r=200;
 for(unsigned pass=0;pass<3;++pass){
  for(uint32_t y=0;y<z.sh;++y){if(!(y&31)&&!go(guard))return false;box(m+size_t(y)*z.sw,z.sw,1,r,tmp,precise);}
  for(uint32_t x=0;x<z.sw;++x){if(!(x&31)&&!go(guard))return false;box(m+x,z.sh,z.sw,r,tmp,precise);}
 }
 return true;
}
void *alloc(size_t n){
#ifdef IQ4_GLOW_HOST142
 return ::iq4_glow_test_alloc142(n);
#else
 return malloc(n);
#endif
}
uint32_t lift(uint32_t v,uint32_t a){return v+((255-v)*a*257+32768)/65536;}
}
extern "C" int iq4_glow_valid_142(uint32_t v){
 return !(v&~255u)&&(v&3)<3&&((v>>2)&3)<3&&((v>>4)&3)<3&&((v>>6)&3)<3;
}
#include "state151.inc"
extern "C" size_t iq4_glow_workspace_142(uint32_t w,uint32_t h,uint32_t s){
 Shape z;return iq4_glow_valid_142(s)&&(s&3)&&shape(w,h,s&3,z)?z.bytes+((s&3)==2?1u:3u)*65536:0;
}
extern "C" int iq4_glow_rgb_142(uint32_t cfg,const uint8_t*src,size_t sn,size_t ss,
 uint8_t*dst,size_t dn,size_t ds,uint32_t w,uint32_t h,uint32_t variant,int(*guard)()){
 if(!iq4_glow_valid_142(cfg)||variant>3)return IQ4_GLOW_INVALID142;
 if(!(cfg&3))return IQ4_GLOW_SKIPPED142;
 Shape z;size_t su=0,du=0;
 if(!shape(w,h,cfg&3,z)||!span(src,sn,ss,w,h,su)||!span(dst,dn,ds,w,h,du))return IQ4_GLOW_INVALID142;
 const uintptr_t a=uintptr_t(src),b=uintptr_t(dst);
 if((a==b&&ss!=ds)||(a!=b&&a<b+du&&b<a+su))return IQ4_GLOW_INVALID142;
 if(!go(guard))return IQ4_GLOW_CANCEL142;
 const bool interpolated=variant==IQ4_GLOW_INTERPOLATED142;
 const size_t alpha_bytes=(z.channels==3?1u:3u)*65536;
 uint8_t*memory=(uint8_t*)alloc(z.bytes+(interpolated?alpha_bytes:0));if(!memory)return IQ4_GLOW_MEMORY142;
 struct Owner {void*p;~Owner(){free(p);}} owner{memory};
 uint16_t*maps=(uint16_t*)memory;
 uint16_t*wide=maps+z.channels*z.n;
 uint16_t*tmp=wide+z.n;
 uint16_t*rows=tmp+(z.sw>z.sh?z.sw:z.sh);
 uint32_t*acc=(uint32_t*)((uintptr_t(rows+z.channels*z.sw)+3)&~uintptr_t(3));
 const bool precise=variant>=IQ4_GLOW_PRECISE142;
 const uint16_t*light=Light142[precise?1:0][(cfg>>6)&3];
 uint32_t factors[256]={};if(z.channels==3)for(uint32_t i=1;i<256;++i)factors[i]=(uint32_t(light[i])<<8)/i;
 uint32_t any=0;
 const unsigned q=variant==0&&z.s>=2?1u:0u,step=1u<<q;
 for(uint32_t y=0;y<h;y+=z.f){
  if(!go(guard))return IQ4_GLOW_CANCEL142;
  memset(acc,0,z.channels*z.sw*4);const uint32_t ymax=y+z.f>h?h:y+z.f;
  for(uint32_t yy=y;yy<ymax;yy+=step){const uint8_t*p=src+yy*ss;
   for(uint32_t x=0;x<w;x+=step){const uint32_t r=p[x*3],g=p[x*3+1],b0=p[x*3+2];
    if(z.channels==1){const uint32_t l=(19595*r+38470*g+7471*b0+32768)>>16;
     acc[x>>z.s]+=light[l>r?l:r];
    }else{const uint32_t m=r>g?(r>b0?r:b0):(g>b0?g:b0),f=factors[m];
     acc[x>>z.s]+=(f*r)>>8;acc[z.sw+(x>>z.s)]+=(f*g)>>8;acc[2*z.sw+(x>>z.s)]+=(f*b0)>>8;}
   }
  }
  for(uint32_t c=0;c<z.channels;++c)for(uint32_t x=0;x<z.sw;++x){
   const uint32_t left=x*z.f,nx=w-left<z.f?w-left:z.f;
   const uint32_t divisor=variant?nx*(ymax-y):(1u<<(2*(z.s-q)));
   const uint32_t v=variant?(acc[c*z.sw+x]+divisor/2)/divisor:acc[c*z.sw+x]/divisor;
   maps[c*z.n+(y>>z.s)*z.sw+x]=uint16_t(v);any|=v;
  }
 }
 if(!any)return IQ4_GLOW_SKIPPED142;
 const uint32_t gain=48+24*((cfg>>2)&3),shift=precise?12:10;
 uint8_t*alpha=memory+z.bytes;
 if(interpolated){
  // Precompute fractional LUT lookup once. A floor-only i/64 lookup discards
  // sub-four-code red lifts even when the Q16 energy map retained them.
  // One/three small tables avoid three multiplies and interpolation per pixel.
  for(uint32_t c=0;c<(z.channels==3?1u:3u);++c){
   if(!go(guard))return IQ4_GLOW_CANCEL142;
   const uint8_t*lut=Lift142[z.channels==3?3:c];
   for(uint32_t e=0;e<65536;++e){const uint32_t p=e*gain,i=p>>12,f=p&4095;
    alpha[c*65536+e]=uint8_t((uint32_t(lut[i])*(4096-f)+uint32_t(lut[i+1])*f+2048)>>12);}
  }
 }
 const uint32_t scale=((cfg>>4)&3)+1,narrow=(14*scale+1)/2,broad=(49*scale+1)/2;
 for(uint32_t c=0;c<z.channels;++c){uint16_t*m=maps+c*z.n;memcpy(wide,m,z.n*2);
  if(!spread(m,z,narrow,tmp,precise,guard)||!spread(wide,z,broad,tmp,precise,guard))return IQ4_GLOW_CANCEL142;
  for(size_t i=0;i<z.n;++i)m[i]=uint16_t((uint32_t(m[i])*154+uint32_t(wide[i])*102+(precise?128:0))>>8);
 }
 for(uint32_t y=0;y<h;++y){
  if(!(y&31)&&!go(guard))return IQ4_GLOW_CANCEL142;
  int fy=int(((y<<8)+128)>>z.s)-128;if(fy<0)fy=0;
  const uint32_t y0=edge(fy>>8,z.sh),y1=edge((fy>>8)+1,z.sh),wy=fy&255;
  uint32_t maxv=0;
  for(uint32_t c=0;c<z.channels;++c)for(uint32_t x=0;x<z.sw;++x){
   uint32_t v=(uint32_t(maps[c*z.n+y0*z.sw+x])*(256-wy)+uint32_t(maps[c*z.n+y1*z.sw+x])*wy)>>8;
   rows[c*z.sw+x]=uint16_t(v);if(v>maxv)maxv=v;
  }
  const uint8_t*in=src+y*ss;uint8_t*out=dst+y*ds;
  if(in!=out)memcpy(out,in,size_t(w)*3);
  const uint32_t maxidx=(maxv*gain)>>shift;
  if(!(interpolated?alpha[maxv]:Lift142[z.channels==3?3:0][maxidx]))continue;
  for(uint32_t x=0;x<w;++x){
   int fx=int(((x<<8)+128)>>z.s)-128;if(fx<0)fx=0;
   const uint32_t x0=edge(fx>>8,z.sw),x1=edge((fx>>8)+1,z.sw),wx=fx&255;
   for(uint32_t c=0;c<3;++c){const uint16_t*row=rows+(z.channels==3?c*z.sw:0);
    const uint32_t e=(uint32_t(row[x0])*(256-wx)+uint32_t(row[x1])*wx)>>8;
    const uint32_t idx=(e*gain)>>shift;
    const uint32_t opacity=interpolated?alpha[(z.channels==3?0:c*65536)+e]:Lift142[z.channels==3?3:c][idx];
    out[x*3+c]=uint8_t(lift(in[x*3+c],opacity));
   }
  }
 }
 return go(guard)?IQ4_GLOW_APPLIED142:IQ4_GLOW_CANCEL142;
}
Iq4GlowPixels142::~Iq4GlowPixels142(){free(owned);}
int Iq4GlowPixels142::prepare(uint32_t cfg,const uint8_t*rgb,uint32_t w,uint32_t h,int(*guard)(),uint8_t*exclusive){
 if(attempted)return snapshot==cfg&&source==rgb&&width==w&&height==h?result:0;
 attempted=true;snapshot=cfg;source=pixels=rgb;width=w;height=h;
 if(!iq4_glow_valid_142(cfg))return 0;
 if(!(cfg&3)){result=1;return result;}
 if(!rgb||!w||!h||w>5660||h>5660||uint64_t(w)*h>max_pixels)return 0;
 if(!go(guard))return 0;
 const size_t bytes=size_t(w)*h*3;
 if(exclusive&&exclusive!=rgb)return 0;
 uint8_t*output=exclusive;
 if(!output){owned=(uint8_t*)alloc(bytes);output=owned;}
 // Optional visual processing: allocation failure retains the valid ordinary
 // image. Never modify a shared native/DE buffer or suppress RAW to force it.
 if(!output){result=1;return result;}
 const int r=iq4_glow_rgb_142(cfg,rgb,bytes,w*3,output,bytes,w*3,w,h,IQ4_GLOW_INTERPOLATED142,guard);
 if(r==IQ4_GLOW_APPLIED142){pixels=output;result=1;}
 else if(r==IQ4_GLOW_MEMORY142||r==IQ4_GLOW_SKIPPED142){free(owned);owned=nullptr;result=1;}
 return result;
}
