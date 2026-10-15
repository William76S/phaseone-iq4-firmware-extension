#include "localization.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char q[0x200],manager[0x790],holder[32],language[0x3650];
static uintptr_t current;
static unsigned reject;
static void put(void*p,size_t o,uintptr_t v){memcpy((char*)p+o,&v,8);}
int iq4_f4_native_current_02(uintptr_t*out){*out=current;return current!=0;}
int iq4_native_self_read_01(void*c,uintptr_t p,void*out,size_t n){(void)c;if(reject)return 0;void*beg[]={q,manager,holder,language};size_t len[]={sizeof q,sizeof manager,sizeof holder,sizeof language};for(unsigned i=0;i<4;++i)if(p>=(uintptr_t)beg[i]&&p+n<=((uintptr_t)beg[i]+len[i])){memcpy(out,(void*)p,n);return 1;}return 0;}
int main(void){put(q,0,0xb91f48);put(q,0x1c8,(uintptr_t)manager);put(manager,0,0xb8f358);put(manager,8,(uintptr_t)q);put(manager,0x788,(uintptr_t)holder);put(holder,0x10,(uintptr_t)language);put(language,0,0xc13048);current=(uintptr_t)q;
 for(unsigned i=0;i<9;++i){uintptr_t family=(uintptr_t)language+(i%3==1?0x3588:i%3==2?0x35c8:0x3548);put(language,0x3540,family);unsigned char before[sizeof language];memcpy(before,language,sizeof language);int chinese=i%3==1;assert(iq4_l10n_chinese_70()==chinese);assert(!strcmp(iq4_l10n_text_70("Ready"),chinese?"就绪":"Ready"));assert(!strcmp(iq4_l10n_title_text_70(language,1252),chinese?"比例遮罩":"Ratio Mask"));assert(!strcmp(iq4_l10n_title_text_70(language,116),chinese?"手动":"Manual"));assert(!strcmp(iq4_l10n_title_text_70(language,1260),chinese?"手动白平衡":"Manual White Balance"));assert(!strcmp(iq4_l10n_title_text_70(language,IQ4_L10N_JPEG_CROP112),chinese?"JPEG裁切":"JPEG Crop"));assert(!memcmp(before,language,sizeof language));}
 reject=1;assert(!iq4_l10n_chinese_70());reject=0;put(manager,8,0);assert(!iq4_l10n_chinese_70());put(manager,8,(uintptr_t)q);put(language,0,0xc130a8);assert(!iq4_l10n_chinese_70());put(language,0,0xc13048);current=0;assert(!iq4_l10n_chinese_70());puts("PASS production self-read owner chain; native Chinese family; dynamic EN/ZH/JP switching; read failure; no native writes");return 0;
}
