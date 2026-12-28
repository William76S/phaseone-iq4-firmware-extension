#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "tools/firmware/ratio_grid_77/grid.h"
#define IQ4_NATIVE_HOST_FIXTURE
#include "tools/firmware/native_runtime_01/self_read.c"
static unsigned fills, reads, fail, mismatch;
static void record_fill(void *s,const F1Rect16*r,const F1Rect16*c,const F1Color16*k) {
 assert(s&&r&&c&&k);++fills;
}
#define RECT_VT ((uintptr_t)0xb73b98)
#define NATIVE_FILL ((uintptr_t)record_fill)
#include "tools/firmware/perspective_90/runtime.inc"
#define count(x) (sizeof(x)/sizeof((x)[0]))
static uint64_t lv[0x1310/8], control[0xd0/8], group[0x200/8];
long iq4_native_original_syscall_01(long n,...) {
 if(n==172)return 91;
 assert(n==270);va_list v; va_start(v,n);
 assert(va_arg(v,long)==91);
 struct OwnIoVector01*d=va_arg(v,struct OwnIoVector01*);
 assert(va_arg(v,unsigned long)==1);
 struct OwnIoVector01*s=va_arg(v,struct OwnIoVector01*);
 va_end(v);
 assert(d->bytes==s->bytes);size_t size=d->bytes;
 if(++reads==fail){if(!mismatch)return -1;memset(d->base,0xff,size);return size;}
 for(unsigned i=0;i<count(pc90_pins_table);i++){
  const Pc90Pin *p=&pc90_pins_table[i];
  if((uintptr_t)s->base==p->va&&p->n==size){memcpy(d->base,p->bytes,size);return size;}
 }
 for(unsigned i=0;i<count(Pc91CapturePins);i++){
  const Pc91CapturePin *p=&Pc91CapturePins[i];
  if((uintptr_t)s->base==p->va&&p->bytes==size){memcpy(d->base,p->data,size);return size;}
 }
 assert(size==8&&(uintptr_t)s->base>0x1000000);memcpy(d->base,s->base,size);return size;
}
int main(int argc,char **argv){
 assert(argc==2||argc==3);mismatch=argc==3;
 fail=(unsigned)atoi(argv[1]);
 unsigned pins=count(pc90_pins_table)+count(Pc91CapturePins);
 lv[0]=0xb9a9d8;lv[0x1300/8]=(uintptr_t)control;
 control[0]=0xba73f0;control[0x80/8]=(uintptr_t)group;group[0]=0xbee6e0;group[0xe8/8]=0xbee700;
 const float pose[2]={90,12};memcpy(group+0x1a8/8,pose,8);
 F1Rect16 full={RECT_VT,80,0,640,480};
 F1Facts16 f={.engine_w=14204,.engine_h=10652,.roi={RECT_VT,0,0,14204,10652},.scale_bits=0x41b00000,.normal_scale_bits=0x41b00000,.projected=full};
 Iq4GridGeometry77 g={full,full};
 iq4_pc_set_focal_90(105);iq4_pc_enable_90(1);
 pc90_draw((uintptr_t)lv,1,&f,&g);unsigned first=reads, before=fills;
 iq4_pc_enable_90(0);pc90_draw((uintptr_t)lv,1,&f,&g);
 assert(iq4_pc_view_90().status==PC90_OFF&&reads==first&&fills==before);
 iq4_pc_enable_90(1);
 for(unsigned i=0;i<5;++i)pc90_draw((uintptr_t)lv,1,&f,&g);
 printf("pins=%u, one failed read=%u, first reads=%u fills=%u, after off/on + five draws reads=%u fills=%u state=%u\n",pins,fail,first,before,reads-first,fills-before,iq4_pc_view_90().status);
 if(mismatch)assert(fail&&fail<=pins&&reads==first&&fills==0&&iq4_pc_view_90().status==PC90_POSE);
 else assert(reads>first&&fills>before&&iq4_pc_view_90().status==PC90_READY);
}
