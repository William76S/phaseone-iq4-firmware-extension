/* Included in the existing, pinned native menu translation unit. A separate
 * tree belongs only to the left LV popup; no shared navigator/list nodes. */
#include "perspective.h"
#include "capture.h"
static const unsigned pc90_focals[]={23,28,32,35,40,45,50,55,60,70,75,80,90,100,105,110,120,135,150,180,210,240,250};
#define PC90_FOCAL_COUNT (sizeof pc90_focals/sizeof *pc90_focals)
static void *pc90_menu,*pc90_lens_menu,*pc90_rows[4],*pc90_lenses[PC90_FOCAL_COUNT];
static uintptr_t pc90_menu_table[24],pc90_item_table[22];
static unsigned pc90_menu_ready,pc90_menu_failed;
static char *pc90_number(char *b,int32_t n,int value,int fraction,const char *suffix){
 if(!b||n<=0)return (char*)"";Writer w={b,n,0};
 if(value<0){ch(&w,'-');value=-value;}
 decimal(&w,(unsigned)value/(fraction?10u:1u));
 if(fraction){ch(&w,'.');ch(&w,(char)('0'+value%10));}
 while(*suffix)ch(&w,*suffix++);b[w.i]=0;return b;
}
static const char *pc90_status_text(unsigned v){
 static const char *const names[]={"Off","Waiting for Live View","Select Lens Focal Length","Tilt Unavailable",
  "Use Normal Landscape View","150MP Sensor Required","Tilt Outside Preview Range","Pitch Guide Ready"};
 return v<sizeof names/sizeof *names?names[v]:"Unavailable";
}
static char *pc90_name(void *p,char *b,int32_t n){
 if(p==pc90_menu)return text(b,n,"Perspective Correction");
 if(p==pc90_lens_menu)return text(b,n,"Lens Focal Length");
 for(unsigned i=0;i<PC90_FOCAL_COUNT;++i)if(p==pc90_lenses[i])return pc90_number(b,n,(int)pc90_focals[i],0," mm");
 const char *const names[]={"Auto Correct JPEG","Preview Status","Last JPEG","Capture Pitch"};
 for(unsigned i=0;i<4;++i)if(p==pc90_rows[i])return text(b,n,names[i]);
 return text(b,n,"");
}
static char *pc90_value(void *p,char *b,int32_t n){
 if(p==pc90_menu||p==pc90_rows[0])return text(b,n,iq4_pc_enabled_90()?"On":"Off");
 if(p==pc90_lens_menu)return iq4_pc_focal_90()?pc90_number(b,n,(int)iq4_pc_focal_90(),0," mm"):text(b,n,"Not Set");
 for(unsigned i=0;i<PC90_FOCAL_COUNT;++i)if(p==pc90_lenses[i])return text(b,n,iq4_pc_focal_90()==pc90_focals[i]?"Selected":"");
 Pc90View v=iq4_pc_view_90();
 if(p==pc90_rows[1])return text(b,n,pc90_status_text(v.status));
 if(p==pc90_rows[2]){
  static const char *const results[]={"No Corrected JPEG Yet","Correcting JPEG","Corrected JPEG Saved",
   "Capture Tilt Unavailable","Select Lens Focal Length","Tilt Outside Correction Range",
   "Correction Source Unsupported","Correction Buffer Unavailable","Correction Interrupted","Corrected JPEG Save Failed",
   "Zero Pitch: Original Saved","Correction Was Off","No Capture Angle: Unchanged","Outside Range: Original JPEG Saved"};
  unsigned status=iq4_pc_photo_status_91();
  return text(b,n,status<sizeof results/sizeof *results?results[status]:"Unavailable");
 }
 if(p==pc90_rows[3]){
  const int32_t angle=iq4_pc_photo_pitch_92();
  if(angle==INT32_MIN)return text(b,n,"Unavailable");
  return pc90_number(b,n,angle,1," deg");
 }
 return text(b,n,"");
}
static uint32_t pc90_activate(void *p){
 if(p==pc90_rows[0]){iq4_pc_enable_90(!iq4_pc_enabled_90());return 0;}
 for(unsigned i=0;i<PC90_FOCAL_COUNT;++i)if(p==pc90_lenses[i]){iq4_pc_set_focal_90(pc90_focals[i]);return 1;}
 return 0;
}
static void *pc90_make(size_t n,uintptr_t construct,uintptr_t *table){
 void *p=native_new(n);if(!p)return NULL;ctor(construct,p);put(p,0,(uintptr_t)&table[2]);return p;
}
void *iq4_pc_menu_root_90(void){
 if(pc90_menu_failed)return NULL;
 if(!pc90_menu_ready){
  pc90_menu_failed=1; /* Also prevents reentrant construction. */
  for(unsigned i=0;i<24;++i)pc90_menu_table[i]=word(0xb8f9a8+8*i);
  for(unsigned i=0;i<22;++i)pc90_item_table[i]=word(0xb90738+8*i);
  pc90_menu_table[5]=(uintptr_t)pc90_name;pc90_menu_table[6]=(uintptr_t)pc90_value;
  pc90_item_table[5]=(uintptr_t)pc90_name;pc90_item_table[6]=(uintptr_t)pc90_value;pc90_item_table[12]=(uintptr_t)pc90_activate;
  pc90_menu=pc90_make(0x118,0x4e5744,pc90_menu_table);
  pc90_lens_menu=pc90_make(0x118,0x4e5744,pc90_menu_table);
  if(!pc90_menu||!pc90_lens_menu)goto fail;
  iq4_l10n_title_bind_70(pc90_menu,IQ4_L10N_PERSPECTIVE90);
  iq4_l10n_title_bind_70(pc90_lens_menu,IQ4_L10N_PERSPECTIVE_LENS90);
  for(unsigned i=0;i<4;++i){pc90_rows[i]=pc90_make(0x38,0x4e9d30,pc90_item_table);
   if(!pc90_rows[i])goto fail;append(pc90_menu,pc90_rows[i]);}
  for(unsigned i=0;i<PC90_FOCAL_COUNT;++i){pc90_lenses[i]=pc90_make(0x38,0x4e9d30,pc90_item_table);
   if(!pc90_lenses[i])goto fail;append(pc90_lens_menu,pc90_lenses[i]);}
  append(pc90_menu,pc90_lens_menu);pc90_menu_ready=1;
 }
 pc90_menu_failed=0;return pc90_menu;
fail:pc90_menu_failed=1;return NULL; /* Partial native ownership is retained, never retried. */
}
