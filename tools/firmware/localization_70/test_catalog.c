#include "localization.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int chinese;
int iq4_l10n_host_chinese_70(void){return chinese;}
static const struct {const char *en,*zh;} entries[]={
#define L70(a,b) {a,b},
#include "catalog.def"
#undef L70
};
static int utf8(const char*s){unsigned i=0;while(s[i]){unsigned char c=s[i];unsigned n=c<128?1:(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:0;if(!n)return 0;for(unsigned j=1;j<n;++j)if(((unsigned char)s[i+j]&0xc0)!=0x80)return 0;i+=n;}return 1;}
int main(void){unsigned tests=0;char out[160];
 chinese=1;
 assert(!strcmp(iq4_l10n_literal_157(out,32,"Cannot read LUT.cube"),"Cannot read LUT.cube"));
 assert(!strcmp(iq4_l10n_literal_157(out,32,"Ready"),"Ready"));
 assert(!strcmp(iq4_l10n_literal_157(out,6,"中文.cube"),"中"));
 for(unsigned language=0;language<3;++language){chinese=language==1;
  for(unsigned i=0;i<sizeof entries/sizeof*entries;++i){const char*expect=chinese?entries[i].zh:entries[i].en;
   assert(!strcmp(iq4_l10n_text_70(entries[i].en),expect));
   for(unsigned n=1;n<80;++n){memset(out,0x5a,sizeof out);assert(iq4_l10n_copy_70(out,n,entries[i].en)==out);assert(memchr(out,0,n)&&out[n]==0x5a&&utf8(out));assert(!strncmp(out,expect,strlen(out)));++tests;}
  }
 }
 static const char* unchanged[]={"XPan 65:24","IIQ+JPEG","4K","764p","480p","H.264 / 24 Mbps","50%","5:4","7:6","17:6","Factory text not in catalog"};
 for(unsigned i=0;i<sizeof unchanged/sizeof*unchanged;++i){chinese=1;assert(!strcmp(iq4_l10n_copy_70(out,sizeof out,unchanged[i]),unchanged[i]));++tests;}
 assert(!strcmp(iq4_l10n_copy_70(NULL,40,"On"),"")&&!strcmp(iq4_l10n_copy_70(out,0,"On"),""));
 unsigned char menu[0x118];memset(menu,0x5a,sizeof menu);for(unsigned id=1252;id<=IQ4_L10N_FILM_SETTINGS151;++id){iq4_l10n_title_bind_70(menu,id);unsigned read;memcpy(&read,menu+0x14,4);assert(read==id);for(unsigned j=0;j<sizeof menu;++j)if(j<0x14||j>=0x18)assert(menu[j]==0x5a);assert((*iq4_l10n_title_text_70(NULL,id)!=0)==(id!=IQ4_L10N_STANDBY_TRACE99));++tests;}
 for(unsigned lang=0;lang<2;++lang){chinese=lang;assert(!strcmp(iq4_l10n_text_70("Restore to default"),lang?"恢复默认":"Restore to default"));assert(!strcmp(iq4_l10n_text_70("Follow Ratio Mask"),lang?"跟随比例遮罩":"Follow Ratio Mask"));assert(!*iq4_l10n_title_text_70(NULL,1268));assert(IQ4_L10N_STANDBY96==1267&&IQ4_L10N_STANDBY_TRACE99==1268&&IQ4_L10N_MELODY99==1269);assert(IQ4_L10N_JPEG_CROP112==1270);assert(IQ4_L10N_DIGITAL_ZOOM132==1272);assert(!strcmp(iq4_l10n_title_text_70(NULL,1272),lang?"数码变焦":"Digital Zoom"));assert(!strcmp(iq4_l10n_title_text_70(NULL,1270),lang?"JPEG裁切":"JPEG Crop"));assert(!strcmp(iq4_l10n_title_text_70(NULL,1269),lang?"旋律试播":"Melody Test"));assert(!strcmp(iq4_l10n_title_text_70(NULL,1267),lang?"待命模式":"Standby Mode"));assert(!strcmp(iq4_l10n_title_text_70(NULL,116),lang?"手动":"Manual"));assert(!strcmp(iq4_l10n_title_text_70(NULL,1260),lang?"手动白平衡":"Manual White Balance"));}assert(!strcmp(iq4_l10n_text_70("Step"),"步进"));assert(!strcmp(iq4_l10n_title_text_70(NULL,1263),"色温步进"));assert(!strcmp(iq4_l10n_title_text_70(NULL,1264),"色调步进"));assert(!*iq4_l10n_title_text_70(NULL,117)); assert(!strcmp(iq4_l10n_title_text_70(NULL,1261),"选择时：当前值获取"));
 puts("PASS exact private catalog; Chinese/English/Chinese; every byte capacity valid UTF8 with canary; technical tokens; isolated native title field");printf("%u checks\n",tests);return 0;
}
