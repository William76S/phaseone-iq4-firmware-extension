#include "localization.h"
#include "../native_runtime_01/self_read.h"
#include "../f4_native_source_02/native_calls.h"
#include <stddef.h>
#include <string.h>

/* Private extension catalog; factory Custom 3 (116) is deliberately renamed
 * Manual. Other factory Language resources/text remain unchanged. */
struct L70Entry { const char *english,*chinese; };
static const struct L70Entry catalog[]={
#define L70(a,b) {a,b},
#include "catalog.def"
#undef L70
};
#ifndef IQ4_L10N_HOST
static int read70(uintptr_t p,void *out,size_t n) {
 return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&iq4_native_self_read_01(NULL,p,out,n)==1;
}
static int chinese_language70(uintptr_t language) {
 uintptr_t vt,active;
 /* Original Language::SetFont selects exactly these resident family caches.
  * Reading it afresh permits Chinese -> English and back without a reboot. */
 return read70(language,&vt,8)&&vt==0xc13048&&
   read70(language+0x3540,&active,8)&&active==language+0x3588;
}
int iq4_l10n_chinese_70(void) {
 uintptr_t q,vt,manager,back,holder,language;
 return iq4_f4_native_current_02(&q)==1&&read70(q,&vt,8)&&vt==0xb91f48&&
  read70(q+0x1c8,&manager,8)&&read70(manager,&vt,8)&&vt==0xb8f358&&
  read70(manager+8,&back,8)&&back==q&&read70(manager+0x788,&holder,8)&&
  read70(holder+0x10,&language,8)&&chinese_language70(language);
}
#else
extern int iq4_l10n_host_chinese_70(void);
int iq4_l10n_chinese_70(void) { return iq4_l10n_host_chinese_70()==1; }
static int chinese_language70(uintptr_t language) {(void)language;return iq4_l10n_chinese_70();}
#endif
static const char *translate70(const char *s,int chinese) {
 if(!s)return "";
 if(chinese)for(unsigned i=0;i<sizeof catalog/sizeof *catalog;++i)
  if(!strcmp(s,catalog[i].english))return catalog[i].chinese;
 return s;
}
const char *iq4_l10n_text_70(const char *s) {return translate70(s,iq4_l10n_chinese_70());}
char *iq4_l10n_copy_70(char *out,int32_t count,const char *s) {
 if(!out||count<=0)return (char *)"";
 if(!s||!*s){out[0]=0;return out;}
 return iq4_l10n_literal_157(out,count,iq4_l10n_text_70(s));
}
char *iq4_l10n_literal_157(char *out,int32_t count,const char *s) {
 if(!out||count<=0)return (char *)"";
 if(!s)s="";
 size_t used=0,limit=(size_t)count-1;
 /* Native callbacks use bounded byte buffers. Do not split a UTF-8 glyph at
  * their end; every catalog string is valid BMP UTF-8 as factory Chinese is. */
 while(s[used]) {
  unsigned char c=(unsigned char)s[used];size_t width=c<0x80?1:c<0xe0?2:c<0xf0?3:4;
  if(width>limit-used)break;
  for(size_t i=0;i<width;++i) {if(!s[used+i])goto done;out[used+i]=s[used+i];}
  used+=width;
 }
done: out[used]=0;return out;
}
void iq4_l10n_title_bind_70(void *menu,uint32_t id) {
 /* Pinned original SubMenu::GetId reads uint32_t at +0x14. The native
  * popup/navigator requests it on every root/child change, including Back. */
 if(menu&&id>=IQ4_L10N_RATIO70&&id<=IQ4_L10N_FILM_SETTINGS151)memcpy((char *)menu+0x14,&id,4);
}
const char *iq4_l10n_title_text_70(void *language,uint32_t id) {
 /* Title 1268 is retired; retain its empty slot so subsequent IDs stay fixed. */
 static const char *const titles[]={"Ratio Mask","Opacity","Video Settings",
  "Double Exposure","First Shot Opacity","JPEG Size","XQD Storage","JPEG Timing","Manual White Balance","Pick: Get current values","Step","Temperature Step","Tint Step","Perspective Correction","Lens Focal Length","Standby Mode","","Melody Test","JPEG Crop","Dynamic Frequency","Digital Zoom","Color LUT","Apply LUT","LUT Strength","LUT Library","SD LUT Library","XQD LUT Library","JPEG Glow","Glow Mode","Glow Strength","Glow Radius","Highlight Start","Film Grain","Grain Strength","Grain Size","Film Settings"};
 if(id==116)return translate70("Manual",chinese_language70((uintptr_t)language));
 if(id<IQ4_L10N_RATIO70||id>IQ4_L10N_FILM_SETTINGS151)return "";
 return translate70(titles[id-IQ4_L10N_RATIO70],chinese_language70((uintptr_t)language));
}
