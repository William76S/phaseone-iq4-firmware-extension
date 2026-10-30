#define _GNU_SOURCE
/* Actual production JPEG file/probe/entropy decoder with generated JPEG input.
 * Only the camera-path syscall mapping is a host port. This establishes 8K
 * file metadata and LCD-sized decode compatibility, not 8K RAW rendering or
 * device acceptance. Link the already pinned libjpeg-turbo source dependency. */
#include "../stock_jpeg_decode_55_memory/decode.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <jpeglib.h>

static char fixture_path[80];
static unsigned opens,reads;
static int cancelled;
static int guard(void *ctx){return ctx==(void *)0x1234&&!cancelled;}
long iq4_gallery_syscall_55(long op,...){
    va_list ap;va_start(ap,op);long a=va_arg(ap,long),b=va_arg(ap,long),c=va_arg(ap,long);va_end(ap);
    if(op==SYS_openat){const char *path=(const char *)b;
        assert(!strcmp(path,"/run/media/xqdcard/DCIM/100PHASE/CF123456.JPG")||
               !strcmp(path,"/run/media/sdcard/DCIM/100PHASE/CF123456.JPG"));
        ++opens;return open(fixture_path,(int)c);
    }
    if(op==SYS_fstat)return fstat((int)a,(struct stat *)b);
    if(op==SYS_read){++reads;return read((int)a,(void *)b,(size_t)c);}
    if(op==SYS_lseek)return lseek((int)a,(off_t)b,(int)c);
    if(op==SYS_close)return close((int)a);
    abort();
}
static unsigned char *jpeg(uint32_t w,uint32_t h,unsigned orientation,unsigned long *bytes){
    struct jpeg_compress_struct c={0};struct jpeg_error_mgr error;
    c.err=jpeg_std_error(&error);jpeg_create_compress(&c);
    unsigned char *encoded=NULL;jpeg_mem_dest(&c,&encoded,bytes);
    c.image_width=w;c.image_height=h;c.input_components=3;c.in_color_space=JCS_RGB;
    jpeg_set_defaults(&c);jpeg_set_quality(&c,100,TRUE);jpeg_start_compress(&c,TRUE);
    unsigned char exif[32]={'E','x','i','f',0,0,'I','I',42,0,8,0,0,0,1,0,
        0x12,1,3,0,1,0,0,0,0,0,0,0,0,0,0,0};
    exif[24]=(unsigned char)orientation;jpeg_write_marker(&c,JPEG_APP0+1,exif,sizeof exif);
    unsigned char *row=malloc((size_t)w*3);assert(row);
    for(uint32_t x=0;x<w;++x){row[x*3]=x<w/2?230:20;row[x*3+1]=80;row[x*3+2]=x<w/2?20:230;}
    while(c.next_scanline<h){JSAMPROW p=row;assert(jpeg_write_scanlines(&c,&p,1)==1);}
    jpeg_finish_compress(&c);jpeg_destroy_compress(&c);free(row);return encoded;
}
static void write_fixture(const unsigned char *p,size_t n){
    int f=open(fixture_path,O_WRONLY|O_TRUNC|O_NOFOLLOW);assert(f>=0);
    size_t used=0;while(used<n){ssize_t wrote=write(f,p+used,n-used);assert(wrote>0);used+=(size_t)wrote;}
    assert(!close(f));
}
int main(void){
    const char *xqd="/run/media/xqdcard/DCIM/100PHASE/CF123456.JPG";
    const char *sd="/run/media/sdcard/DCIM/100PHASE/CF123456.JPG";
    strcpy(fixture_path,"/tmp/iq4-jpeg8k80-decode-XXXXXX");int f=mkstemp(fixture_path);assert(f>=0&&!close(f));
    const uint32_t stride=800*3+16;const size_t capacity=(size_t)stride*480;
    unsigned char *rgb=malloc(capacity);assert(rgb);
    static const uint32_t dimensions[][3]={{7680,5760,1},{5759,7680,1},{7680,5759,6}};
    for(unsigned i=0;i<sizeof dimensions/sizeof *dimensions;++i){
        uint32_t w=dimensions[i][0],h=dimensions[i][1],orientation=dimensions[i][2];
        unsigned long bytes=0;unsigned char *encoded=jpeg(w,h,orientation,&bytes);assert(encoded&&bytes>4);
        unsigned char *copy=malloc(bytes);assert(copy);memcpy(copy,encoded,bytes);write_fixture(encoded,bytes);
        struct Iq4JpegDecodeResult55 r={0};
        assert(iq4_stock_jpeg_probe_file_55(xqd,guard,(void *)0x1234,&r)==1);
        assert(r.source_width==w&&r.source_height==h&&r.source_orientation==orientation&&!r.rows);
        memset(rgb,0x55,capacity);
        assert(iq4_stock_jpeg_decode_file_55(sd,rgb,capacity,stride,800,480,guard,(void *)0x1234,&r)==1);
        assert(r.source_width==w&&r.source_height==h&&r.source_orientation==orientation);
        assert(r.width&&r.width<=800&&r.height&&r.height<=480&&r.rows==r.height);
        for(uint32_t y=0;y<r.height;++y){
            assert(rgb[y*stride+6]>rgb[y*stride+8]+150);
            assert(rgb[y*stride+(r.width-3)*3+2]>rgb[y*stride+(r.width-3)*3]+150);
            for(uint32_t x=r.width*3;x<stride;++x)assert(rgb[y*stride+x]==0x55);
        }
        assert(!memcmp(encoded,copy,bytes));
        assert(iq4_stock_jpeg_decode_crop_file_55(xqd,0,0,w/2,h,rgb,capacity,stride,800,480,guard,(void *)0x1234,&r)==1);
        assert(r.source_width==w&&r.source_height==h&&r.rows==r.height&&r.width<=800&&r.height<=480);
        assert(rgb[6]>rgb[8]+150);
        cancelled=1;unsigned old=opens;
        assert(iq4_stock_jpeg_decode_file_55(xqd,rgb,capacity,stride,800,480,guard,(void *)0x1234,&r)==0&&!r.rows&&opens==old);cancelled=0;
        size_t short_bytes=bytes/2;copy[short_bytes-2]=0xff;copy[short_bytes-1]=0xd9;write_fixture(copy,short_bytes);
        assert(iq4_stock_jpeg_decode_file_55(xqd,rgb,capacity,stride,800,480,guard,(void *)0x1234,&r)==0&&!r.rows);
        free(copy);free(encoded);
    }
    assert(opens&&reads);free(rgb);assert(!unlink(fixture_path));
    puts("PASS actual JPEG file/entropy decoder: 7680 long edge with landscape/portrait/odd aspect, EXIF orientation, LCD fit/crop, immutable source and rejected incomplete entropy; host only");return 0;
}
