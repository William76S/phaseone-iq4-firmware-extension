#include "tool_ui_107.h"
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdexcept>
#include <initializer_list>
namespace {
alignas(8) unsigned char controls[2][0x300],children[2][0x100],dialogs[2][0x600];
alignas(8) unsigned char manager[0x200],root[0x300],xf[0x300],frame[0x800],label[0xb0],panel[0x80];
alignas(8) unsigned char settings[0x3000];
alignas(8) uint64_t threads[2][2],canvas[2],font[2];
alignas(8) unsigned char box[24];
uintptr_t selected,current_thread;
uint32_t milliseconds;unsigned snapshots,formats,draws,destroys;
unsigned subscriptions,invalidations;
unsigned native_reads,snapshot_change_after,snapshot_throw_at;
uint32_t next_milliseconds;
bool break_owner_after_snapshot;
bool pin_ok=true,throw_snapshot=false,switch_page=false;
char drawn[32];
uint32_t drawn_fg,drawn_bg;
struct Span {const unsigned char *base;size_t n;};
const Span spans[]={{controls[0],sizeof controls},{children[0],sizeof children},{dialogs[0],sizeof dialogs},
 {manager,sizeof manager},{root,sizeof root},{xf,sizeof xf},{frame,sizeof frame},{label,sizeof label},{panel,sizeof panel},
 {settings,sizeof settings},{(unsigned char *)threads,sizeof threads},{(unsigned char *)canvas,sizeof canvas},{(unsigned char *)font,sizeof font},{box,sizeof box}};
template<class T>void put(void *p,size_t o,T v){memcpy((unsigned char *)p+o,&v,sizeof v);}
template<class T>T value(const void *p,size_t o=0){T v{};memcpy(&v,(const unsigned char *)p+o,sizeof v);return v;}
uintptr_t address(const void *p){return (uintptr_t)p;}
void require(bool ok){if(!ok)abort();}
uintptr_t get_root(uintptr_t p){require(p==address(manager));return address(root);}
bool is_current(uintptr_t p){return p==selected;}
uintptr_t thread(){return current_thread;}
int format(char *b,size_t n,const char *f,unsigned seconds){require((uintptr_t)f==0xbadaa0);++formats;return snprintf(b,n,"%us",seconds);}
void text(uintptr_t c,uintptr_t b,uintptr_t f,void *fg,void *bg,unsigned x,unsigned y,const char *s){
 require(c==address(canvas)&&b==address(box)&&f==address(font)&&x==1&&y==1);++draws;snprintf(drawn,sizeof drawn,"%s",s);
 drawn_fg=value<uint32_t>(fg);drawn_bg=value<uint32_t>(bg);
}
void destroy(void *){++destroys;}
uintptr_t event(uintptr_t p){require(p==address(settings+0x28e0));return p+8;}
void subscribe(uintptr_t p,uintptr_t e){require((p==address(controls[0]+0x80)||p==address(controls[1]+0x80))&&e==address(settings+0x28e8));++subscriptions;}
void invalidate(uintptr_t p,unsigned reason){require(!reason&&(p==address(label)||p==address(children[0])||p==address(children[1])||p==address(dialogs[0])||p==address(dialogs[1])));++invalidations;}
void boolean(void *p,uintptr_t name){put(p,0,uintptr_t(0x9f18e0));put(p,8,uintptr_t(0x9f1988));put(p,0x10,name);}
void fixture(){
 memset(controls,0,sizeof controls);memset(children,0,sizeof children);memset(dialogs,0,sizeof dialogs);
 memset(manager,0,sizeof manager);memset(root,0,sizeof root);memset(xf,0,sizeof xf);memset(frame,0,sizeof frame);
 milliseconds=3000;snapshots=formats=draws=destroys=0;pin_ok=true;throw_snapshot=switch_page=false;
 native_reads=snapshot_change_after=snapshot_throw_at=0;next_milliseconds=0;break_owner_after_snapshot=false;
 subscriptions=invalidations=0;
 current_thread=address(threads[0]);put(manager,0,uintptr_t(0xb8f358));put(manager,8,current_thread);put(root,0x40,address(xf));put(root,0x238,address(frame));
 put(root,0x20,address(settings));put(settings,0x28e0,uintptr_t(0x9f1c50));put(settings,0x28e8,uintptr_t(0x9f1cf8));put(settings,0x28f0,uintptr_t(0xbb1638));
 put(xf,0,uintptr_t(0xbd5758));boolean(xf+0xe0,0xbd4d58);put(frame,0,uintptr_t(0xbf8660));
 boolean(frame+0x290,0xbf8438);boolean(frame+0x368,0xbf8450);boolean(frame+0x440,0xbf8468);
 put(label,0,uintptr_t(0xb846f0));put(panel,0x6f,(unsigned char)1);
 put(label,0x8c,uint32_t(0xffeeeeee));put(label,0x90,uint32_t(0x00001122));
 put(box,0,uintptr_t(0xb73b98));put(box,0x10,100);put(box,0x14,45);
 for(unsigned i=0;i<2;++i){
  put(controls[i],0,uintptr_t(0xbadbb0));put(controls[i],0x80,uintptr_t(0xbadd10));put(controls[i],0x88,current_thread);put(controls[i],0x98,address(children[i]));
  put(children[i],0,uintptr_t(0xba6ef8));put(children[i],8,address(controls[i]));
  put(dialogs[i],0,uintptr_t(i==0?0xba1d98:0xba2608));put(dialogs[i],0xb0,address(manager));
  const uintptr_t source=i==0?address(frame+0x290):address(xf+0xe0);
  put(controls[i],0x270,source);put(children[i],0x90,source);
  put(dialogs[i],i==0?0x400:0x3c0,address(controls[i]));
 }
 put(dialogs[0],0x3f0,address(label));put(dialogs[0],0x3e8,address(panel));
 iq4_delay_tool_register_107(controls[0],manager,dialogs[0],1);
 iq4_delay_tool_register_107(controls[1],manager,dialogs[1],2);
 selected=address(dialogs[0]);
}
int overlay(unsigned i){return iq4_delay_tool_draw_107(children[i],canvas,box,font);}
int progress(){return iq4_delay_tool_label_107(label,canvas,box,font);}
}
extern "C" uintptr_t delay_tools107_host_target(uintptr_t p){
 switch(p){case 0x710b0c:return (uintptr_t)&thread;case 0x4e1a2c:return (uintptr_t)&get_root;
 case 0x4e159c:return (uintptr_t)&is_current;case 0x409f30:return (uintptr_t)&format;
 case 0x47b1cc:return (uintptr_t)&text;case 0x7158c4:return (uintptr_t)&destroy;
 case 0x4173b0:return (uintptr_t)&event;case 0x70fed8:return (uintptr_t)&subscribe;case 0x4ac06c:return (uintptr_t)&invalidate;default:abort();}
}
extern "C" int delay_tools107_host_pins(){return pin_ok;}
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n){
 ++native_reads;
 if((p==0x3ea8a90||p==0x3ea8b08)&&n==4){uint32_t fixture=p==0x3ea8a90?0xff000000:0xffffffff;memcpy(out,&fixture,n);return 1;}
 for(const auto &s:spans){const uintptr_t at=address(s.base);if(p>=at&&n<=s.n&&p-at<=s.n-n){memcpy(out,(const void *)p,n);return 1;}}
 return 0;
}
extern "C" int iq4_delay_countdown_107(uintptr_t p,uint32_t *out){
 require(p==address(xf+0xe0));++snapshots;if(throw_snapshot||snapshot_throw_at==snapshots)throw std::runtime_error("snapshot");
 if(switch_page)selected=0;
 const uint32_t captured=milliseconds;
 if(snapshot_change_after==snapshots)milliseconds=next_milliseconds;
 if(break_owner_after_snapshot&&snapshots==2)put(children[0],8,address(controls[1]));
 if(!captured)return 0;*out=captured;return 1;
}
static void preflight_regressions(){
 fixture();milliseconds=0;native_reads=snapshots=0;
 require(overlay(0)==0&&progress()==0&&overlay(1)==0);
 require(native_reads==0&&snapshots==3&&draws==0&&formats==0);
 uintptr_t remote=0x1111,abort_dto=0x2222;
 native_reads=snapshots=0;
 require(iq4_delay_tool_input_107(0x12345678,0x87654320,&remote,&abort_dto)==0);
 require(native_reads==0&&snapshots==0&&remote==0x1111&&abort_dto==0x2222);
 // A matching address is only a candidate, even with no active countdown.
 // Wrong UI thread and damaged native ownership must still refuse input.
 current_thread=address(threads[1]);
 require(iq4_delay_tool_input_107(address(frame+0x290),address(children[0]),&remote,&abort_dto)==0);
 require(remote==0x1111&&abort_dto==0x2222);
 milliseconds=3000;require(overlay(0)==0&&progress()==0&&draws==0);
 current_thread=address(threads[0]);put(children[0],8,address(controls[1]));
 require(iq4_delay_tool_input_107(address(frame+0x290),address(children[0]),&remote,&abort_dto)==0);
 require(overlay(0)==0&&progress()==0&&draws==0);
 // The first query is advisory: commit/cancel between queries must not draw
 // its cached value. Both the button and progress-label path recheck it.
 for(unsigned label_path:{0u,1u}){
  fixture();snapshot_change_after=1;next_milliseconds=0;
  require((label_path?progress():overlay(0))==0&&snapshots==2&&draws==0&&formats==0);
  fixture();snapshot_change_after=1;next_milliseconds=2000;
  require((label_path?progress():overlay(0))==1&&snapshots==2&&!strcmp(drawn,"2s"));
  // A ticket published just after a negative preflight preserves this native
  // draw. Its regular notification dirties the control for the next draw.
  fixture();milliseconds=0;snapshot_change_after=1;next_milliseconds=3000;native_reads=0;
  require((label_path?progress():overlay(0))==0&&native_reads==0&&snapshots==1&&draws==0);
  iq4_delay_tool_event_107(controls[0],settings+0x28e8);require(invalidations==3);
  require((label_path?progress():overlay(0))==1&&!strcmp(drawn,"3s"));
  fixture();snapshot_throw_at=2;
  require((label_path?progress():overlay(0))==0&&snapshots==2&&draws==0&&formats==0);
  fixture();break_owner_after_snapshot=true;
  require((label_path?progress():overlay(0))==0&&snapshots==2&&draws==0&&formats==0);
 }
 fixture();milliseconds=3000;native_reads=snapshots=0;
 require(overlay(0)==1&&snapshots==2&&native_reads>0);
 iq4_delay_tool_timer_destroy_107(controls[0]+0xa8);
 native_reads=snapshots=0;require(overlay(0)==0&&progress()==0&&native_reads==0&&snapshots==0);
 iq4_delay_tool_timer_destroy_107(controls[1]+0xa8);
}
int main(){
 fixture();unsigned char before[sizeof controls];memcpy(before,controls,sizeof controls);
 require(subscriptions==2);iq4_delay_tool_event_107(controls[0],settings+0x28e8);require(invalidations==3);
 iq4_delay_tool_event_107(controls[0],settings+0x28e0);require(invalidations==3);
 require(overlay(0)==1&&progress()==1&&draws==2&&!strcmp(drawn,"3s"));require(!memcmp(before,controls,sizeof controls));
 require(drawn_fg==0xffeeeeee&&drawn_bg==0x00001122);
 require(overlay(0)==1&&drawn_fg==0xff000000&&drawn_bg==0xffffffff);
 require(overlay(1)==1);selected=address(dialogs[1]);require(overlay(1)==1&&progress()==1);
 iq4_delay_tool_event_107(controls[1],settings+0x28e8);require(invalidations==5);
 iq4_delay_tool_event_107(controls[0],settings+0x28e8);require(invalidations==8);
 uintptr_t remote=0,abort_dto=0;
 require(iq4_delay_tool_input_107(address(xf+0xe0),address(children[1]),&remote,&abort_dto)==1&&remote==address(xf+0xe0)&&!abort_dto);
 selected=address(dialogs[0]);
 require(iq4_delay_tool_input_107(address(frame+0x290),address(children[0]),&remote,&abort_dto)==1&&abort_dto==address(frame+0x440));
 require(iq4_delay_tool_input_107(address(frame+0x368),0,&remote,&abort_dto)==1);
 require(iq4_delay_tool_input_107(address(frame+0x440),0,&remote,&abort_dto)==1);
 require(iq4_delay_tool_input_107(address(xf+0xe0),address(children[0]),&remote,&abort_dto)==0);
 require(iq4_delay_tool_frame_action_107(address(dialogs[0]),&remote,&abort_dto)==1);
 require(iq4_delay_tool_frame_action_107(address(dialogs[1]),&remote,&abort_dto)==0);
 for(uint32_t ms:{0u,1u,500u,999u,1001u,31000u}){milliseconds=ms;require(overlay(0)==0&&progress()==0);}
 for(uint32_t ms:{1000u,2000u,30000u}){milliseconds=ms;require(overlay(0)==1&&progress()==1);}
 throw_snapshot=true;require(overlay(0)==0&&progress()==0);throw_snapshot=false;
 switch_page=true;require(overlay(0)==1);switch_page=false;
 require(iq4_delay_tool_input_107(address(frame+0x290),address(children[0]),&remote,&abort_dto)==0);
 selected=address(dialogs[0]);
 current_thread=address(threads[1]);require(overlay(0)==0&&progress()==0);current_thread=address(threads[0]);
 put(manager,8,address(threads[1]));require(overlay(0)==0);put(manager,8,current_thread);
 put(controls[0],0x88,address(threads[1]));require(overlay(0)==0);put(controls[0],0x88,current_thread);
 pin_ok=false;require(overlay(0)==0);pin_ok=true;
 put(panel,0x6f,(unsigned char)0);require(progress()==0);put(panel,0x6f,(unsigned char)1);
 put(children[0],8,address(controls[1]));require(overlay(0)==0);put(children[0],8,address(controls[0]));
 put(frame+0x440,0x10,uintptr_t(0));require(overlay(0)==0);put(frame+0x440,0x10,uintptr_t(0xbf8468));
 require(iq4_delay_tool_draw_107(children[0],canvas,box,nullptr)==0);
 put(box,0x10,801);require(overlay(0)==0);put(box,0x10,100);
 iq4_delay_tool_timer_destroy_107(controls[0]+0xa8);require(destroys==1&&overlay(0)==0&&progress()==0);
 selected=address(dialogs[1]);require(overlay(1)==1);iq4_delay_tool_timer_destroy_107(controls[1]+0xa8);require(overlay(1)==0&&destroys==2);
 preflight_regressions();
 puts("tool delay UI: ticket preflight counts/races, original exposure bindings, current/native identities, FA progress panel, cancellation mappings and finite cleanup PASS");
}
