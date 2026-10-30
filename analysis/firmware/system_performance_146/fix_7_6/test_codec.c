#define _GNU_SOURCE 1
#include "../../../../tools/firmware/stock_jpeg_decode_55_memory/decode.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>
extern int old_crop146(const uint8_t*,size_t,uint32_t,uint32_t,uint32_t,uint32_t,uint8_t*,size_t,uint32_t,uint32_t,uint32_t,int(*)(void*),void*,struct Iq4JpegDecodeResult55*);
static const char*fixture;static size_t read_bytes;static unsigned opens;
static int guard(void*c){(void)c;return 1;}
long iq4_gallery_syscall_55(long op,...){va_list ap;va_start(ap,op);long a=va_arg(ap,long),b=va_arg(ap,long),c=va_arg(ap,long);va_end(ap);
 if(op==SYS_openat){++opens;return open(fixture,(int)c);}
 if(op==SYS_fstat)return fstat((int)a,(struct stat*)b);
 if(op==SYS_read){ssize_t r=read((int)a,(void*)b,(size_t)c);if(r>0)read_bytes+=(size_t)r;return r;}
 if(op==SYS_lseek)return lseek((int)a,(off_t)b,(int)c);
 if(op==SYS_close)return close((int)a);abort();}
int main(int argc,char**argv){assert(argc==2);fixture=argv[1];FILE*f=fopen(fixture,"rb");assert(f&&!fseek(f,0,SEEK_END));long n=ftell(f);assert(n>0&&!fseek(f,0,SEEK_SET));uint8_t*p=malloc(n);assert(p&&fread(p,1,n,f)==(size_t)n&&!fclose(f));
 struct Iq4JpegDecodeResult55 a={0},b={0};int old=iq4_stock_jpeg_probe_bytes_55(p,n,&a);
 int now=iq4_stock_jpeg_probe_file_55("/run/media/xqdcard/DCIM/100PHASE/CF123456.JPG",guard,0,&b);
 assert(old==now);if(now)assert(!memcmp(&a,&b,sizeof a));
 const size_t probed=read_bytes;unsigned compared=0;
 if(old){
  const uint32_t strides[]={180*3+16,800*3+16,1600*3+16};
  for(unsigned i=0;i<3;++i)for(unsigned crop=0;crop<2;++crop){
   uint32_t mw=(strides[i]-16)/3,mh=i==0?180:i==1?480:1200;
   size_t cap=(size_t)strides[i]*mh;uint8_t*x=malloc(cap),*y=malloc(cap);assert(x&&y);memset(x,0x55,cap);memset(y,0x55,cap);
   uint32_t rx=crop?a.source_width/4:0,ry=crop?a.source_height/5:0,rw=a.source_width-rx,rh=a.source_height-ry;
   struct Iq4JpegDecodeResult55 q={0},r={0};
   int before=old_crop146(p,n,rx,ry,rw,rh,x,cap,strides[i],mw,mh,guard,0,&q);
   int after=iq4_stock_jpeg_decode_crop_rgb_55(p,n,rx,ry,rw,rh,y,cap,strides[i],mw,mh,guard,0,&r);
   assert(before==after&&!memcmp(&q,&r,sizeof q));if(after==1)assert(!memcmp(x,y,cap));
   ++compared;free(x);free(y);
  }
 }
 printf("{\"file_bytes\":%ld,\"metadata_bytes_read\":%zu,\"probe_result\":%d,\"source_orientation\":%u,\"exact_decode_comparisons\":%u}\n",n,probed,now,b.source_orientation,compared);free(p);
}
