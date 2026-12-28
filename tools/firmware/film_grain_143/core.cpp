/* SPDX-License-Identifier: GPL-2.0-only
 * IQ4 film grain: deterministic, spatially correlated monochromatic texture.
 * Original implementation, not a port of Ricoh's native grain engine.
 */
#include "grain.h"
#include "tables.inc"
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifdef IQ4_GRAIN_HOST143
extern "C" void *iq4_grain_test_alloc143(size_t);
#endif
namespace {
constexpr uint64_t max_pixels=24026700;
bool go(int(*guard)()){return !guard||guard()!=0;}
void *allocate(size_t n){
#ifdef IQ4_GRAIN_HOST143
 return iq4_grain_test_alloc143(n);
#else
 return malloc(n);
#endif
}
uint32_t mix(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
int16_t noise(uint32_t x,uint32_t y,uint32_t seed){
 const uint32_t v=mix(seed^(x*0x9e3779b9u)^(y*0x85ebca6bu));
 // Sum four uniform variates: symmetric, bounded, approximately Gaussian.
 return int16_t(int(v&255)+int((v>>8)&255)+int((v>>16)&255)+int(v>>24)-510);
}
int rounded(int n,unsigned divisor){return n<0?-int((-n+divisor/2)/divisor):int((n+divisor/2)/divisor);}
bool span(const uint8_t*p,size_t n,size_t stride,uint32_t w,uint32_t h,size_t&used){
 if(!p||stride<size_t(w)*3||stride>SIZE_MAX/h)return false;
 used=(h-1)*stride+size_t(w)*3;return n>=used&&uintptr_t(p)<=UINTPTR_MAX-used;
}
struct Shape {uint32_t cell[2],columns[2];size_t bytes;};
bool shape(uint32_t w,uint32_t h,uint64_t cfg,Shape&z){
 if(!w||!h||w>5660||h>5660||uint64_t(w)*h>max_pixels)return false;
 const uint32_t edge=w>h?w:h;
 z.cell[0]=(edge*((cfg&4)?512u:256u)+1920)/3840;
 const uint32_t minimum=(cfg&4)?512u:256u;
 if(z.cell[0]<minimum)z.cell[0]=minimum;
 z.cell[1]=z.cell[0]*3;
 z.bytes=size_t(w)*sizeof(uint32_t)*2;
 for(unsigned k=0;k<2;++k){z.columns[k]=((w-1)*256)/z.cell[k]+2;z.bytes+=size_t(z.columns[k])*sizeof(int16_t)*2;}
 return true;
}
struct Field {
 uint32_t *positions,columns,cell,seed,row=UINT32_MAX;
 int16_t *a,*b;
 void fill(int16_t*p,uint32_t y){for(uint32_t x=0;x<columns;++x)p[x]=noise(x,y,seed);}
 void at(uint32_t y){
  if(row==y)return;
  if(row!=UINT32_MAX&&row+1==y){int16_t*t=a;a=b;b=t;fill(b,y+1);}
  else {fill(a,y);fill(b,y+1);}row=y;
 }
 // Normalized interpolation weights already include variance correction.
 // |top*ya+bot*yb| < 68 million, so signed 32-bit arithmetic is sufficient.
 int sample(uint32_t x,unsigned ya,unsigned yb)const{
  const uint32_t p=positions[x],i=p&16383u;
  const int xa=(p>>14)&511u,xb=p>>23;
  const int top=int(a[i])*xa+int(a[i+1])*xb;
  const int bot=int(b[i])*xa+int(b[i+1])*xb;
  return rounded(top*int(ya)+bot*int(yb),65536);
 }
};
}
extern "C" int iq4_grain_valid_143(uint64_t s){return !(uint32_t(s)&~7u);}
extern "C" size_t iq4_grain_workspace_143(uint32_t w,uint32_t h,uint64_t cfg){
 Shape z;return iq4_grain_valid_143(cfg)&&(cfg&3)&&shape(w,h,cfg,z)?z.bytes:0;
}
extern "C" int iq4_grain_rgb_143(uint64_t cfg,const uint8_t*src,size_t sn,size_t ss,
 uint8_t*dst,size_t dn,size_t ds,uint32_t w,uint32_t h,int(*guard)()){
 if(!iq4_grain_valid_143(cfg))return IQ4_GRAIN_INVALID143;
 if(!(cfg&3))return IQ4_GRAIN_SKIPPED143;
 Shape z;size_t su=0,du=0;
 if(!shape(w,h,cfg,z)||!span(src,sn,ss,w,h,su)||!span(dst,dn,ds,w,h,du))return IQ4_GRAIN_INVALID143;
 const uintptr_t a=uintptr_t(src),b=uintptr_t(dst);
 if((a==b&&ss!=ds)||(a!=b&&a<b+du&&b<a+su))return IQ4_GRAIN_INVALID143;
 if(!go(guard))return IQ4_GRAIN_CANCEL143;
 uint8_t*memory=(uint8_t*)allocate(z.bytes);if(!memory)return IQ4_GRAIN_MEMORY143;
 struct Owner {void*p;~Owner(){free(p);}} owner{memory};
 Field field[2]{};uint8_t*cursor=memory;
 for(unsigned k=0;k<2;++k){field[k].positions=(uint32_t*)cursor;cursor+=w*4;}
 for(unsigned k=0;k<2;++k){auto&f=field[k];f.cell=z.cell[k];f.columns=z.columns[k];
  f.seed=uint32_t(cfg>>32)^(k?0xa511e9b3u:0x63d83595u);
  f.a=(int16_t*)cursor;cursor+=f.columns*2;f.b=(int16_t*)cursor;cursor+=f.columns*2;
  for(uint32_t x=0;x<w;++x){const uint32_t pos=(uint64_t(x)*65536)/f.cell,frac=pos&255;
   // Cell >= 256, so i <= x <= 5659 fits in 14 bits. The two
   // normalized weights include 256 and each need nine bits.
   f.positions[x]=(pos>>8)|(uint32_t(GrainWeights143[frac][0])<<14)|
                  (uint32_t(GrainWeights143[frac][1])<<23);}
 }
 const uint16_t*amplitudes=GrainAmplitude143[(cfg&3)-1];
 for(uint32_t y=0;y<h;++y){
  if(!(y&15)&&!go(guard))return IQ4_GRAIN_CANCEL143;
  unsigned ya[2],yb[2];for(unsigned k=0;k<2;++k){auto&f=field[k];const uint32_t p=(uint64_t(y)*65536)/f.cell;
   ya[k]=GrainWeights143[p&255][0];yb[k]=GrainWeights143[p&255][1];f.at(p>>8);}
  const uint8_t*in=src+y*ss;uint8_t*out=dst+y*ds;
  for(uint32_t x=0;x<w;++x){
   const int r=in[x*3],g=in[x*3+1],b0=in[x*3+2];
   const unsigned l=(77*r+150*g+29*b0+128)>>8;
   const int value=rounded(7*field[0].sample(x,ya[0],yb[0])+3*field[1].sample(x,ya[1],yb[1]),8);
   int delta=rounded(value*amplitudes[l],4096);
   const int mn=r<g?(r<b0?r:b0):(g<b0?g:b0),mx=r>g?(r>b0?r:b0):(g>b0?g:b0);
   const int headroom=mn<255-mx?mn:255-mx;
   // A common, symmetrically bounded delta retains RGB channel differences,
   // without colored speckles, clipping bias or lifting exact black/white.
   if(delta>headroom)delta=headroom;if(delta<-headroom)delta=-headroom;
   out[x*3]=uint8_t(r+delta);out[x*3+1]=uint8_t(g+delta);out[x*3+2]=uint8_t(b0+delta);
  }
 }
 return go(guard)?IQ4_GRAIN_APPLIED143:IQ4_GRAIN_CANCEL143;
}
Iq4GrainPixels143::~Iq4GrainPixels143(){free(owned);}
int Iq4GrainPixels143::prepare(uint64_t cfg,const uint8_t*rgb,uint32_t w,uint32_t h,int(*guard)(),uint8_t*exclusive){
 if(attempted)return snapshot==cfg&&source==rgb&&width==w&&height==h?result:0;
 attempted=true;snapshot=cfg;source=pixels=rgb;width=w;height=h;
 if(!iq4_grain_valid_143(cfg))return 0;
 if(!(cfg&3)){result=1;return result;}
 Shape z;if(!shape(w,h,cfg,z)||!rgb||!go(guard)||(exclusive&&exclusive!=rgb))return 0;
 const size_t bytes=size_t(w)*h*3;uint8_t*output=exclusive;
 if(!output){owned=(uint8_t*)allocate(bytes);output=owned;}
 if(!output){result=1;return result;}
 const int r=iq4_grain_rgb_143(cfg,rgb,bytes,w*3,output,bytes,w*3,w,h,guard);
 if(r==IQ4_GRAIN_APPLIED143){pixels=output;result=1;}
 else if(r==IQ4_GRAIN_MEMORY143||r==IQ4_GRAIN_SKIPPED143){free(owned);owned=nullptr;result=1;}
 return result;
}
#include "state.inc"
