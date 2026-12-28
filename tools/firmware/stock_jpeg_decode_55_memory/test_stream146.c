#define _GNU_SOURCE 1
/* Tests the real file adapter against a synthetic marker stream. The header
 * parser is a port here; actual libjpeg compatibility is tested separately. */
#include "decode.h"
#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>
static char fixture[]="/tmp/iq4-probe146-XXXXXX";
static size_t read_bytes,read_calls,header_size,short_read;
static unsigned opens,stats,guards,cancel_at;
static unsigned interrupted157;
static int changed,close_failure,seek_failure,parser_calls;
static const char *path="/run/media/xqdcard/DCIM/100PHASE/CF123456.JPG";
static int guard(void*c){assert(c==(void*)1);return ++guards!=cancel_at;}
long iq4_gallery_syscall_55(long op,...){
 va_list ap;va_start(ap,op);long a=va_arg(ap,long),b=va_arg(ap,long),c=va_arg(ap,long);va_end(ap);
 if(op==SYS_openat){++opens;return open(fixture,(int)c);}
 if(op==SYS_fstat){int rc=fstat((int)a,(struct stat*)b);if(++stats==2&&changed)((struct stat*)b)->st_ino++;return rc;}
 if(op==SYS_lseek)return seek_failure?-1:lseek((int)a,(off_t)b,(int)c);
 if(op==SYS_read){++read_calls;
  if(interrupted157){--interrupted157;errno=EINTR;return -1;}
  size_t n=(size_t)c;if(short_read&&n>short_read)n=short_read;ssize_t r=read((int)a,(void*)b,n);if(r>0)read_bytes+=(size_t)r;return r;}
 if(op==SYS_close){int rc=close((int)a);return close_failure?-1:rc;}abort();
}
int iq4_stock_jpeg_probe_bytes_55(const uint8_t*p,size_t n,struct Iq4JpegDecodeResult55*r){
 ++parser_calls;assert(n==header_size+2&&p[0]==255&&p[1]==216&&p[n-2]==255&&p[n-1]==217);
 *r=(struct Iq4JpegDecodeResult55){5660,4245,0,0,0,6};return 1;
}
int iq4_stock_jpeg_decode_rgb_55(const uint8_t*a,size_t b,uint8_t*c,size_t d,uint32_t e,uint32_t f,uint32_t g,int(*h)(void*),void*i,struct Iq4JpegDecodeResult55*j){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;abort();}
int iq4_stock_jpeg_decode_crop_rgb_55(const uint8_t*a,size_t b,uint32_t c,uint32_t d,uint32_t e,uint32_t f,uint8_t*g,size_t h,uint32_t i,uint32_t j,uint32_t k,int(*l)(void*),void*m,struct Iq4JpegDecodeResult55*n){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;(void)k;(void)l;(void)m;(void)n;abort();}
static void save(const uint8_t*p,size_t n){int f=open(fixture,O_WRONLY|O_TRUNC);assert(f>=0);assert(write(f,p,n)==(ssize_t)n);assert(!close(f));}
static void reset(void){read_bytes=read_calls=stats=guards=0;cancel_at=0;changed=seek_failure=0;short_read=0;}
int main(void){
 int f=mkstemp(fixture);assert(f>=0&&!close(f));size_t n=12u*1024u*1024u;uint8_t*p=calloc(1,n);assert(p);
 p[0]=255;p[1]=216;p[2]=255;p[3]=225;p[4]=0;p[5]=38;
 p[42]=255;p[43]=218;p[44]=0;p[45]=8;header_size=52;p[n-2]=255;p[n-1]=217;save(p,n);
 struct Iq4JpegDecodeResult55 r={0};
 assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==1&&r.source_orientation==6&&r.rows==0);
 assert(read_bytes==4098&&read_calls==2&&stats==2);size_t measured=read_bytes;
 reset();interrupted157=1;
 assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==1&&read_calls==3&&read_bytes==4098);
 reset();interrupted157=9;
 assert(!iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)&&read_calls==9&&!read_bytes);
 reset();interrupted157=1;cancel_at=3;
 assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==-1&&read_calls==1&&!read_bytes);
 reset();short_read=1;assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==1&&read_bytes==header_size+2);
 reset();changed=1;assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==0&&!r.source_width);
 reset();cancel_at=3;assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==-1&&!r.source_width);
 reset();seek_failure=1;assert(!iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)&&!r.source_width);
 reset();p[n-1]=0;save(p,n);assert(!iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r));p[n-1]=217;
 p[44]=0;p[45]=1;save(p,n);assert(!iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r));p[45]=8;
 // A header crosses many read boundaries; no fixed APP/header-size rejection.
 p[4]=255;p[5]=255;p[42]=p[43]=p[44]=p[45]=0;
 p[65539]=255;p[65540]=218;p[65541]=0;p[65542]=8;header_size=65549;save(p,n);
 reset();assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==1&&read_bytes<100000);
 // Single immutable load for multiple consumers; rejects overwriting ownership.
 reset();struct Iq4JpegFile146 file={0};unsigned old=opens;
 assert(iq4_jpeg_file_load_146(path,guard,(void*)1,&file)==1&&file.size==n&&read_bytes==n&&opens==old+1);
 assert(!memcmp(file.bytes,p,n));assert(!iq4_jpeg_file_load_146(path,guard,(void*)1,&file)&&opens==old+1);
 iq4_jpeg_file_dispose_146(&file);assert(!file.bytes&&!file.size);iq4_jpeg_file_dispose_146(&file);
 reset();old=opens;assert(!iq4_stock_jpeg_probe_file_55("/tmp/foreign.JPG",guard,(void*)1,&r)&&opens==old);
 // Unknown close prevents both header publication and all later opens.
 close_failure=1;assert(iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)==-2&&!r.source_width);
 old=opens;assert(!iq4_stock_jpeg_probe_file_55(path,guard,(void*)1,&r)&&opens==old);
 free(p);assert(!unlink(fixture));printf("PASS JPEG file I/O: 12 MiB probe reads %zu bytes; short reads, large APP, invalid markers/tail, cancellation, identity change, immutable replay ownership and close quarantine\n",measured);
}
