#include "decode.h"
#include <assert.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
static const char *fixture;
static size_t bytes_read,read_calls,guard_calls;
static int guard(void *ctx){(void)ctx;++guard_calls;return 1;}
long iq4_gallery_syscall_55(long n,...){
 va_list ap;va_start(ap,n);long a=va_arg(ap,long),b=va_arg(ap,long),c=va_arg(ap,long);va_end(ap);
 if(n==SYS_openat)return open(fixture,(int)c);
 if(n==SYS_fstat)return fstat((int)a,(struct stat*)b);
 if(n==SYS_read){ssize_t r=read((int)a,(void*)b,(size_t)c);++read_calls;if(r>0)bytes_read+=(size_t)r;return r;}
 if(n==SYS_close)return close((int)a);abort();
}
/* Header parser is an explicit port here; only the production file loading
 * behavior is measured. It reports no decoded rows and checks JPEG markers. */
int iq4_stock_jpeg_probe_bytes_55(const uint8_t*p,size_t n,struct Iq4JpegDecodeResult55*r){
 assert(n>=4&&p[0]==255&&p[1]==216&&p[n-2]==255&&p[n-1]==217);r->source_width=3840;r->source_height=2880;r->source_orientation=1;return 1;
}
int iq4_stock_jpeg_decode_rgb_55(const uint8_t*a,size_t b,uint8_t*c,size_t d,uint32_t e,uint32_t f,uint32_t g,int(*h)(void*),void*i,struct Iq4JpegDecodeResult55*j){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;return 0;}
int iq4_stock_jpeg_decode_crop_rgb_55(const uint8_t*a,size_t b,uint32_t c,uint32_t d,uint32_t e,uint32_t f,uint8_t*g,size_t h,uint32_t i,uint32_t j,uint32_t k,int(*l)(void*),void*m,struct Iq4JpegDecodeResult55*n){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;(void)k;(void)l;(void)m;(void)n;return 0;}
int main(int argc,char **argv){assert(argc==2);fixture=argv[1];struct stat st;assert(!stat(fixture,&st));struct Iq4JpegDecodeResult55 r;
 assert(iq4_stock_jpeg_probe_file_55("/run/media/xqdcard/DCIM/100PHASE/CF123456.JPG",guard,NULL,&r)==1&&r.rows==0);
 assert(bytes_read==(size_t)st.st_size);
 printf("{\"file_bytes\":%zu,\"bytes_read_for_metadata_only\":%zu,\"read_calls\":%zu,\"guard_calls\":%zu,\"decoded_rows\":%u}\n",(size_t)st.st_size,bytes_read,read_calls,guard_calls,r.rows);
}
