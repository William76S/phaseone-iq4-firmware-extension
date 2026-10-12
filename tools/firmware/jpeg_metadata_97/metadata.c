#include "metadata.h"
#include <stddef.h>
#include <string.h>

static void le16(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void le32(uint8_t*p,uint32_t v){le16(p,v);le16(p+2,v>>16);}
static uint32_t be16(const uint8_t*p){return ((uint32_t)p[0]<<8)|p[1];}
static unsigned text_length(const char*p,unsigned cap){
 for(unsigned n=0;n<cap;++n){unsigned c=(unsigned char)p[n];if(!c)return n;
  if(c<32||c>126)return cap;
 }return cap;
}
static int leap(unsigned y){return !(y%4)&&(y%100||!(y%400));}
static void two(char*p,unsigned v){p[0]=(char)('0'+v/10);p[1]=(char)('0'+v%10);}
static void date(uint32_t seconds,char out[20]){
 /* uint32 seconds bounds this loop to 137 years and avoids libc's shared tm. */
 uint32_t days=seconds/86400u,clock=seconds%86400u;unsigned year=1970,month=1;
 for(;;){unsigned n=365u+(unsigned)leap(year);if(days<n)break;days-=n;++year;}
 static const uint8_t lengths[12]={31,28,31,30,31,30,31,31,30,31,30,31};
 for(;;){unsigned n=lengths[month-1]+(month==2&&(unsigned)leap(year));if(days<n)break;days-=n;++month;}
 two(out,year/100);two(out+2,year%100);out[4]=':';two(out+5,month);
 out[7]=':';two(out+8,days+1);out[10]=' ';two(out+11,clock/3600);
 out[13]=':';two(out+14,(clock/60)%60);out[16]=':';two(out+17,clock%60);out[19]=0;
}
static void entry(uint8_t*t,unsigned off,unsigned tag,unsigned type,unsigned count,uint32_t value){
 le16(t+off,tag);le16(t+off+2,type);le32(t+off+4,count);le32(t+off+8,value);
}
static unsigned string_entry(uint8_t*t,unsigned off,unsigned tag,const char*s,unsigned length,unsigned*tail){
 const unsigned count=length+1;
 if(count<=4){entry(t,off,tag,2,count,0);memcpy(t+off+8,s,count);}
 else{entry(t,off,tag,2,count,*tail);memcpy(t+*tail,s,count);*tail+=count;if(*tail&1)++*tail;}
 return off+12;
}
static unsigned make_app1(uint8_t out[384],const Iq4JpegMetadata97*m,unsigned make_n,unsigned model_n){
 memset(out,0,384);out[0]=0xff;out[1]=0xe1;memcpy(out+4,"Exif\0\0",6);
 uint8_t*t=out+10;t[0]='I';t[1]='I';le16(t+2,42);le32(t+4,8);
 const unsigned n=3u+(make_n!=0)+(model_n!=0),exif=8+2+n*12+4;
 /* IFD0: optional Make/Model, Orientation, DateTime, Exif pointer.
  * Exif IFD: version, DateTimeOriginal, DateTimeDigitized, pixel dimensions. */
 unsigned tail=exif+2+5*12+4;char when[20];date(m->capture_seconds,when);
 le16(t+8,n);unsigned p=10;
 if(make_n)p=string_entry(t,p,0x010f,m->make,make_n,&tail);
 if(model_n)p=string_entry(t,p,0x0110,m->model,model_n,&tail);
 entry(t,p,0x0112,3,1,1);p+=12;
 p=string_entry(t,p,0x0132,when,19,&tail);
 entry(t,p,0x8769,4,1,exif);
 le16(t+exif,5);p=exif+2;
 entry(t,p,0x9000,7,4,0x30323230u);p+=12; /* "0220" */
 p=string_entry(t,p,0x9003,when,19,&tail);
 p=string_entry(t,p,0x9004,when,19,&tail);
 entry(t,p,0xa002,4,1,m->width);p+=12;
 entry(t,p,0xa003,4,1,m->height);
 const unsigned bytes=tail+10,length=bytes-2;out[2]=(uint8_t)(length>>8);out[3]=(uint8_t)length;
 return bytes;
}
int iq4_jpeg_metadata_apply_97(uint8_t*jpeg,uint32_t*bytes,uint32_t capacity,const Iq4JpegMetadata97*m){
 if(!jpeg||!bytes||!m||!*bytes||*bytes>capacity||capacity>104857600u||
    !m->capture_seconds||!m->width||!m->height||m->width>65535||m->height>65535)return IQ4_JPEG_METADATA_INVALID97;
 const uint32_t n=*bytes;const unsigned a=text_length(m->make,sizeof m->make),b=text_length(m->model,sizeof m->model);
 if(a==sizeof m->make||b==sizeof m->model||n<4||jpeg[0]!=0xff||jpeg[1]!=0xd8||
    jpeg[n-2]!=0xff||jpeg[n-1]!=0xd9)return IQ4_JPEG_METADATA_INVALID97;
 uint32_t p=2,insert=2;unsigned sof=0,sos=0,leading=1;
 while(p<n){
  if(jpeg[p++]!=0xff)return IQ4_JPEG_METADATA_INVALID97;
  while(p<n&&jpeg[p]==0xff)++p;if(p==n)return IQ4_JPEG_METADATA_INVALID97;
  const unsigned marker=jpeg[p++];
  if(marker==0||marker==0xd8||marker==0xd9||marker==1||(marker>=0xd0&&marker<=0xd7))return IQ4_JPEG_METADATA_INVALID97;
  if(n-p<2)return IQ4_JPEG_METADATA_INVALID97;const uint32_t length=be16(jpeg+p);
  if(length<2||length>n-p)return IQ4_JPEG_METADATA_INVALID97;
  if(marker==0xe1&&length>=8&&!memcmp(jpeg+p+2,"Exif\0\0",6))return IQ4_JPEG_METADATA_EXISTS97;
  if(leading&&marker==0xe0)insert=p+length;else leading=0;
  if(marker>=0xc0&&marker<=0xcf&&marker!=0xc4&&marker!=0xc8&&marker!=0xcc){
   if(sof||length<8||jpeg[p+2]!=8||be16(jpeg+p+3)!=m->height||be16(jpeg+p+5)!=m->width)return IQ4_JPEG_METADATA_INVALID97;
   const unsigned components=jpeg[p+7];if(!components||length!=8+3*components)return IQ4_JPEG_METADATA_INVALID97;sof=1;
  }
  p+=length;if(marker==0xda){if(length<6||length!=6+2*jpeg[p-length+2])return IQ4_JPEG_METADATA_INVALID97;sos=1;break;}
 }
 if(!sof||!sos)return IQ4_JPEG_METADATA_INVALID97;
 uint8_t app1[384];const unsigned extra=make_app1(app1,m,a,b);
 if(extra>capacity-n)return IQ4_JPEG_METADATA_CAPACITY97;
 memmove(jpeg+insert+extra,jpeg+insert,n-insert);memcpy(jpeg+insert,app1,extra);*bytes=n+extra;
 return IQ4_JPEG_METADATA_OK97;
}
uint32_t iq4_jpeg_metadata_add_97(uint8_t*jpeg,uint32_t bytes,uint32_t capacity,
 uint32_t capture_seconds,uint32_t width,uint32_t height){
 Iq4JpegMetadata97 m={0};m.capture_seconds=capture_seconds;m.width=width;m.height=height;
 memcpy(m.make,"Phase One",10);uint32_t result=bytes;
 return iq4_jpeg_metadata_apply_97(jpeg,&result,capacity,&m)==IQ4_JPEG_METADATA_OK97?result:bytes;
}
