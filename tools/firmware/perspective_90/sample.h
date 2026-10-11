#ifndef IQ4_PC_SAMPLE90_H
#define IQ4_PC_SAMPLE90_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef int (*Pc90Reader)(uintptr_t,void*,size_t);
static int pc90_equal(Pc90Reader read,uintptr_t a,uintptr_t expected){
 uintptr_t v=0;return read(a,&v,8)&&v==expected;
}
static int pc90_sample(Pc90Reader read,uintptr_t lv,float *roll,float *pitch){
 uintptr_t control=0,group=0;uint64_t a=0,b=0;float pair[2];
 if(!read||!roll||!pitch||!lv||lv>UINTPTR_MAX-0x1308||(lv&7)||!pc90_equal(read,lv,0xb9a9d8)||
    !read(lv+0x1300,&control,8)||!control||control>UINTPTR_MAX-0x88||(control&7)||
    !pc90_equal(read,control,0xba73f0)||!read(control+0x80,&group,8)||!group||group>UINTPTR_MAX-0x1b0||(group&7)||
    !pc90_equal(read,group,0xbee6e0)||!pc90_equal(read,group+0xe8,0xbee700)||
    !read(group+0x1a8,&a,8)||!read(group+0x1a8,&b,8)||a!=b)return 0;
 memcpy(pair,&a,8);
 if(!(pair[0]>=-360&&pair[0]<=360&&pair[1]>=-90&&pair[1]<=90))return 0;
 if(pair[0]>180)pair[0]-=360;if(pair[0]<-180)pair[0]+=360;
 *roll=pair[0];*pitch=pair[1];return 1;
}
#endif
