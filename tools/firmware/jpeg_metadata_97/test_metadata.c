#include "metadata.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned u16(const unsigned char*p){return p[0]+256u*p[1];}
static unsigned u32(const unsigned char*p){return u16(p)+65536u*u16(p+2);}
/* Independent TIFF reader for the emitted tag values and offset bounds. */
static const unsigned char*field(const unsigned char*t,unsigned size,unsigned dir,unsigned id,unsigned type,unsigned count){
 assert(dir<size-2);unsigned n=u16(t+dir);assert(n<16&&dir+2+12*n+4<=size);
 unsigned previous=0;
 for(unsigned k=0;k<n;++k){const unsigned char*p=t+dir+2+12*k;unsigned tag=u16(p);assert(tag>previous);previous=tag;
  if(tag==id){assert(u16(p+2)==type&&u32(p+4)==count);unsigned bytes=count*(type==3?2:type==4?4:1);
   if(bytes<=4)return p+8;unsigned off=u32(p+8);assert(off<=size&&bytes<=size-off);return t+off;}
 }return NULL;
}
static unsigned fixture(unsigned char*p,unsigned w,unsigned h){
 static const unsigned char bytes[]={0xff,0xd8,0xff,0xe0,0,7,'J','F','I','F',0,
  0xff,0xc0,0,11,8,0,0,0,0,1,1,0x11,0,
  0xff,0xda,0,8,1,1,0,0,63,0,0x37,0xff,0,0x42,0xff,0xd9};
 memcpy(p,bytes,sizeof bytes);p[16]=(unsigned char)(h>>8);p[17]=(unsigned char)h;
 p[18]=(unsigned char)(w>>8);p[19]=(unsigned char)w;return sizeof bytes;
}
static void check_date(uint32_t seconds,const char*expected,unsigned w,unsigned h){
 unsigned char b[1024],before[64];uint32_t n=fixture(b,w,h),old=n;memcpy(before,b,n);
 Iq4JpegMetadata97 m={0};m.capture_seconds=seconds;m.width=w;m.height=h;
 memcpy(m.make,"Phase One",10);memcpy(m.model,"IQ4 test",9);
 assert(iq4_jpeg_metadata_apply_97(b,&n,sizeof b,&m)==1&&n>old);
 assert(!memcmp(b,before,11)&&b[11]==255&&b[12]==0xe1);
 unsigned extra=2+((unsigned)b[13]<<8)+b[14];assert(extra==n-old);
 assert(!memcmp(b+11+extra,before+11,old-11));
 assert(!memcmp(b+15,"Exif\0\0II\x2a\0",10));
 const unsigned char*t=b+21;unsigned size=extra-10,dir=u32(t+4);
 assert(!strcmp((const char*)field(t,size,dir,0x10f,2,10),"Phase One"));
 assert(!strcmp((const char*)field(t,size,dir,0x110,2,9),"IQ4 test"));
 assert(u16(field(t,size,dir,0x112,3,1))==1);
 assert(!strcmp((const char*)field(t,size,dir,0x132,2,20),expected));
 dir=u32(field(t,size,dir,0x8769,4,1));
 assert(!memcmp(field(t,size,dir,0x9000,7,4),"0220",4));
 assert(!strcmp((const char*)field(t,size,dir,0x9003,2,20),expected));
 assert(!strcmp((const char*)field(t,size,dir,0x9004,2,20),expected));
 assert(u32(field(t,size,dir,0xa002,4,1))==w&&u32(field(t,size,dir,0xa003,4,1))==h);
 unsigned char copy[1024];memcpy(copy,b,sizeof b);uint32_t saved=n;
 assert(iq4_jpeg_metadata_apply_97(b,&n,sizeof b,&m)==IQ4_JPEG_METADATA_EXISTS97&&n==saved&&!memcmp(copy,b,sizeof b));
}
int main(void){
 check_date(1,"1970:01:01 00:00:01",3840,2880);
 check_date(951827696,"2000:02:29 12:34:56",5660,4245);
 check_date(4107542400u,"2100:03:01 00:00:00",4245,5660);
 check_date(UINT32_MAX,"2106:02:07 06:28:15",1,1);
 unsigned char b[1024],copy[1024];Iq4JpegMetadata97 m={0};m.capture_seconds=1;m.width=2;m.height=3;
 uint32_t n=fixture(b,2,3),old=n;memcpy(copy,b,sizeof b);
 assert(iq4_jpeg_metadata_apply_97(b,&n,n,&m)==IQ4_JPEG_METADATA_CAPACITY97&&n==old&&!memcmp(copy,b,sizeof b));
 for(unsigned bad=0;bad<8;++bad){n=fixture(b,2,3);m.capture_seconds=1;m.width=2;m.height=3;memset(m.make,0,sizeof m.make);
  if(bad==0)m.capture_seconds=0;if(bad==1)m.width=3;if(bad==2)m.height=2;
  if(bad==3)memset(m.make,'x',sizeof m.make);if(bad==4)m.make[0]='\n';
  if(bad==5)b[4]=0xff;if(bad==6)b[n-1]=0;if(bad==7)b[27]=1;
  old=n;memcpy(copy,b,sizeof b);assert(iq4_jpeg_metadata_apply_97(b,&n,sizeof b,&m)==0&&n==old&&!memcmp(copy,b,sizeof b));
 }
 n=fixture(b,2,3);old=n;memcpy(copy,b,sizeof b);
 assert(iq4_jpeg_metadata_add_97(b,n,n,1,2,3)==n&&!memcmp(copy,b,sizeof b));
 assert(iq4_jpeg_metadata_add_97(b,n,sizeof b,0,2,3)==n&&!memcmp(copy,b,sizeof b));
 n=iq4_jpeg_metadata_add_97(b,n,sizeof b,1,2,3);assert(n>old);
 /* A JPEG without APP0 gets Exif directly after SOI. */
 old=fixture(b,2,3);memmove(b+2,b+11,old-11);old-=9;n=old;m.capture_seconds=1;m.width=2;m.height=3;memset(m.make,0,sizeof m.make);
 assert(iq4_jpeg_metadata_apply_97(b,&n,sizeof b,&m)==1&&b[2]==255&&b[3]==0xe1);
 puts("PASS bounded JPEG Exif: native date calendar, dimensions, existing-Exif preservation, unchanged entropy and all-or-nothing failures");return 0;
}
