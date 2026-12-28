#define IQ4_F4_SHUTTER_HOST62
#include "shutter.cpp"
#include <assert.h>
#include <stdio.h>
namespace {
alignas(8) unsigned char lv[0xb00],manager[0x800],control[0x300],button[0x100],group[0x6000],ready[0xd8],busy[0xd8],sequence[0xd8],tool[0xd8],xt[0x900],self[0x900];
unsigned standby_mode,throw_video;
unsigned delay_phase,delay_requests,tool_alias;
uintptr_t current_lv,current_manager;int allowed_pins=1,is_current=1,admission=1,requests,last_source,ui_reads;
template<class T> void put(void *p,size_t o,T v) {memcpy((char*)p+o,&v,sizeof v);}
void binit(void *p,unsigned v) {put<uintptr_t>(p,0,0x9f18e0);put<uint8_t>(p,0xc0,v);}
void reset() {
 memset(lv,0,sizeof lv);memset(manager,0,sizeof manager);memset(control,0,sizeof control);memset(button,0,sizeof button);memset(group,0,sizeof group);memset(self,0,sizeof self);memset(xt,0,sizeof xt);
 standby_mode=throw_video=0;standby_lv=standby_button=standby_property=native_button=native_property=delay_button=delay_property=delay_remote=0;
 delay_phase=delay_requests=tool_alias=0;
 current_lv=(uintptr_t)lv;current_manager=(uintptr_t)manager;allowed_pins=is_current=admission=1;requests=last_source=ui_reads=0;
 put<uintptr_t>(lv,0,0xb9a9d8);put<uintptr_t>(lv,0xb0,(uintptr_t)manager);put<uintptr_t>(manager,0,0xb8f358);put<uintptr_t>(lv,0xaa0,(uintptr_t)control);
 put<uintptr_t>(control,0,0xbadbb0);put<uintptr_t>(control,0x98,(uintptr_t)button);put<uintptr_t>(button,0,0xba6ef8);put<uintptr_t>(group,0,0xbd5758);
 binit(group+0xe0,0);binit(group+0x1520,1);put<uintptr_t>(lv,0x308,(uintptr_t)group+0xe0);put<uintptr_t>(control,0x270,(uintptr_t)group+0xe0);put<uintptr_t>(button,0x90,(uintptr_t)group+0xe0);
 binit(ready,1);binit(busy,0);binit(sequence,0);binit(tool,0);put<uintptr_t>(control,0x278,(uintptr_t)ready);put<uintptr_t>(control,0x298,(uintptr_t)busy);put<uintptr_t>(control,0x290,(uintptr_t)sequence);
 put<uintptr_t>(self,0,0xdc2400);put<uintptr_t>(self,0x618,(uintptr_t)group);put<uintptr_t>(self,0x650,(uintptr_t)xt);put<uintptr_t>(self,0x388,(uintptr_t)tool);put<uintptr_t>(xt,0,0xbc4218);binit(xt+0x7e8,1);binit(xt+0x710,0);
 iq4_f4_shutter_ui_cleanup_62(lv);
}
int edge(unsigned e,uintptr_t p=(uintptr_t)group+0xe0,uintptr_t btn=(uintptr_t)button,uintptr_t setter=0x4149b0) {return iq4_f4_touch_edge_62(p,e,btn,setter);}
}
extern "C" unsigned iq4_standby_active_103(void) {return standby_mode==1;}
extern "C" unsigned iq4_standby_mode_96(void) {return standby_mode?1u:0u;}
extern "C" int iq4_delay_cancel_request_105(uintptr_t p){
 if(p!=(uintptr_t)group+0xe0||!delay_phase)return 0;
 if(delay_phase==2){++delay_requests;delay_phase=1;return 0;} // Next timer starts during cancel.
 ++delay_requests;return 1;
}
extern "C" int iq4_delay_tool_input_107(uintptr_t p,uintptr_t b,uintptr_t *remote,uintptr_t *abort){
 if(!tool_alias||p!=(uintptr_t)group+(tool_alias==2?0xe0:0x290)||b!=(uintptr_t)button)return 0;
 *remote=(uintptr_t)group+0xe0;*abort=(uintptr_t)group+0x440;return 1;
}
static uintptr_t missing_word157;
extern "C" int iq4_native_self_read_01(void *,uintptr_t p,void *out,size_t n) {
 if(p==missing_word157){missing_word157=0;return 0;}
 struct Area{unsigned char *p;size_t n;};
 const Area areas[]={{lv,sizeof lv},{manager,sizeof manager},{control,sizeof control},{button,sizeof button},{group,sizeof group},{ready,sizeof ready},{self,sizeof self},{xt,sizeof xt}};
 for(const auto &a:areas)if(p>=(uintptr_t)a.p&&p<=UINTPTR_MAX-n&&p+n<=(uintptr_t)a.p+a.n){memcpy(out,(const void*)p,n);return 1;}
 return 0;
}
extern "C" void *iq4_f4_current_lv_on_ui_62(void) {++ui_reads;return(void*)current_lv;}
extern "C" void *iq4_f4_current_manager_on_ui_62(void) {++ui_reads;return(void*)current_manager;}
extern "C" int shutter_test_pins(void) {return allowed_pins;}
extern "C" int shutter_test_bool(uintptr_t p) {return get<uint8_t>(p,0xc0);}
extern "C" int shutter_test_current(uintptr_t p) {return p==current_lv&&is_current;}
extern "C" int iq4_f4_shutter_request_62(uint32_t source) {++requests;last_source=source;if(throw_video)throw 1;return admission;}
int main() {
 unsigned cases=0;
 const uintptr_t words[]={(uintptr_t)button,(uintptr_t)button+0x90,(uintptr_t)group+0xe0,(uintptr_t)group};
 for(unsigned mode=0;mode<=2;++mode){
  for(uintptr_t address:words){
   reset();standby_mode=mode;admission=0;
   if(mode==1)current_lv=0;
   missing_word157=address;
   assert(edge(1)==(mode!=0)&&!missing_word157);
   assert(edge(0)==(mode!=0)&&requests==(mode!=1));++cases;
  }
 }
 reset();assert(iq4_f4_shutter_admissible_on_ui_62()==1);assert(edge(1)==1&&requests==1&&last_source==1);assert(edge(1)==1&&requests==1);assert(edge(0)==1&&requests==1);++cases;
 reset();admission=0;assert(edge(1)==0&&edge(0)==0&&requests==1);++cases;
 reset();assert(edge(1)==1);admission=0;is_current=0;assert(edge(0)==1);assert(edge(0)==0);++cases;
 reset();assert(edge(1)==1);iq4_f4_shutter_ui_cleanup_62(lv);assert(edge(0)==0);++cases;
 for(unsigned n=0;n<9;++n) {reset();switch(n) {case 0:allowed_pins=0;break;case 1:is_current=0;break;case 2:put<uint8_t>(group,0x1520+0xc0,0);break;case 3:put<uint8_t>(control,0x2a0,1);break;case 4:put<uint8_t>(ready,0xc0,0);break;case 5:put<uint8_t>(busy,0xc0,1);break;case 6:put<uint8_t>(sequence,0xc0,1);break;case 7:current_lv=0;break;case 8:put<uintptr_t>(button,0x90,(uintptr_t)ready);break;}assert(iq4_f4_shutter_admissible_on_ui_62()==0);
 const bool invalid_identity=n==0||n==7||n==8;
 if(invalid_identity){assert(edge(1)==0&&requests==0);}
 else{assert(edge(1)==1&&requests==1);assert(edge(0)==1);}
 ++cases;}
 reset();assert(edge(0)==0);assert(edge(2)==0);assert(edge(1,(uintptr_t)ready)==0);assert(edge(1,(uintptr_t)group+0xe0,(uintptr_t)control)==0);assert(edge(1,(uintptr_t)group+0xe0,(uintptr_t)button,0x41497c)==0);assert(requests==0);++cases;
 reset();assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==1&&last_source==2&&ui_reads==0);++cases;
 reset();admission=0;assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==0&&ui_reads==0);++cases;
 for(unsigned n=0;n<5;++n) {reset();uintptr_t p=(uintptr_t)group+0xe0;unsigned e=1;switch(n) {case 0:e=0;break;case 1:put<uint8_t>(xt,0x7e8+0xc0,0);break;case 2:put<uint8_t>(tool,0xc0,1);break;case 3:p=(uintptr_t)group+8;break;case 4:put<uintptr_t>(self,0,0xbc4218);break;}assert(iq4_f4_xt_forward_62(p,e,(uintptr_t)self)==0&&requests==0&&ui_reads==0);++cases;}
 /* Controller refuses dispatch but owns armed mode: every native-ready
  * condition remains false for admission, yet exact human edges stay paired. */
 for(unsigned n=0;n<6;++n){reset();switch(n){case 0:is_current=0;break;case 1:put<uint8_t>(group,0x1520+0xc0,0);break;case 2:put<uint8_t>(control,0x2a0,1);break;case 3:put<uint8_t>(ready,0xc0,0);break;case 4:put<uint8_t>(busy,0xc0,1);break;case 5:put<uint8_t>(sequence,0xc0,1);break;}
 assert(iq4_f4_shutter_admissible_on_ui_62()==0);admission=0;assert(edge(1)==0&&requests==1);assert(edge(0)==0);++cases;}
 /* Main technical-camera capture uses the same native BoolButton binding,
  * with no current LV widget. Standby consumes both human edges only. */
 reset();current_lv=0;standby_mode=1;admission=0;
 assert(edge(1)==1&&edge(0)==1&&requests==0);++cases;
 /* LV touch/physical-key dispatch shares these two native virtual edges. */
 reset();standby_mode=1;assert(edge(1)==1&&edge(1)==1&&edge(0)==1&&requests==0);++cases;
 /* Never emit an unmatched release after swallowing the matching press. */
 reset();standby_mode=1;assert(edge(1)==1);standby_mode=0;admission=0;
 assert(edge(0)==1&&edge(1)==0&&edge(0)==0&&requests==1);++cases;
 /* Original's existing capture still receives its release after enabling. */
 reset();admission=0;assert(edge(1)==0&&requests==1);standby_mode=1;
 assert(edge(0)==0&&requests==1);assert(edge(1)==1&&edge(0)==1&&requests==1);++cases;
 /* A page transition can omit release; the next Original press still works. */
 reset();current_lv=0;standby_mode=1;assert(edge(1)==1);standby_mode=0;
 assert(edge(1)==0&&edge(0)==0);++cases;
 /* Missing Original release cannot leave a permanent standby bypass. */
 reset();current_lv=0;assert(edge(1)==0);standby_mode=1;
 assert(edge(1)==1&&edge(0)==1&&requests==0);++cases;
 /* Unrelated bool controls, bad identities or foreign groups keep native
  * behavior and cannot be mistaken for the mechanical-sync path. */
 for(unsigned n=0;n<5;++n){reset();current_lv=0;standby_mode=1;uintptr_t p=(uintptr_t)group+0xe0,btn=(uintptr_t)button;
 switch(n){case 0:put<uintptr_t>(group,0,0xbc4218);break;case 1:put<uintptr_t>(button,0,0xba70a0);break;case 2:p=(uintptr_t)ready;put<uintptr_t>(button,0x90,p);break;case 3:allowed_pins=0;break;case 4:btn=0xdead0000;break;}
 assert(edge(1,p,btn)==0&&requests==0);++cases;}
 /* Standby wins over armed video; returning Original restores video, and
  * a video-owned release is still consumed if standby changed meanwhile. */
 reset();standby_mode=1;assert(edge(1)==1&&edge(0)==1&&requests==0);
 standby_mode=0;assert(edge(1)==1&&requests==1);standby_mode=1;assert(edge(0)==1&&requests==1);++cases;
 /* Paused Always On preserves its choice: an unarmed LV still press is
  * consumed instead of forwarding native RemoteCapture/canceling standby. */
 reset();standby_mode=2;admission=0;
 assert(edge(1)==1&&edge(1)==1&&edge(0)==1&&requests==1&&standby_mode==2);++cases;
 /* Video still owns an armed LV press, including an already-running stop. */
 reset();standby_mode=2;
 assert(edge(1)==1&&edge(0)==1&&requests==1&&last_source==1);
 assert(edge(1)==1&&edge(0)==1&&requests==2);++cases;
 /* A recorder dispatch failure cannot convert this refused still input
  * into the native RemoteCapture setter or leak an unmatched release. */
 reset();standby_mode=2;throw_video=1;
 assert(edge(1)==1&&edge(1)==1&&edge(0)==1&&requests==1&&standby_mode==2);++cases;
 /* Changing mode during either kind of consumed press cannot leak its up. */
 reset();standby_mode=2;admission=0;assert(edge(1)==1);standby_mode=0;
 assert(edge(0)==1&&edge(1)==0&&edge(0)==0&&requests==2);++cases;
 reset();standby_mode=2;assert(edge(1)==1);standby_mode=0;admission=0;
 assert(edge(0)==1&&edge(1)==0&&edge(0)==0&&requests==2);++cases;
 /* A lost LV up must not keep blocking a later explicit Original choice. */
 for(unsigned failed=0;failed<2;++failed){
  reset();standby_mode=2;admission=0;throw_video=failed;
  assert(edge(1)==1&&requests==1);
  // Cleanup from another page does not complete this press.
  iq4_f4_shutter_ui_cleanup_62(manager);
  assert(edge(1)==1&&requests==1);
  // The original page leaves without an up. Its widget addresses may
  // be reused by the next LV, which must accept the first recorder stop.
  iq4_f4_shutter_ui_cleanup_62(lv);admission=1;throw_video=0;
  assert(edge(1)==1&&requests==2&&edge(0)==1);++cases;
 }
 reset();standby_mode=2;admission=0;assert(edge(1)==1);standby_mode=0;
 assert(edge(1)==0&&edge(0)==0&&requests==2);++cases;
 /* A paired LV survives an active-to-paused transition on the same
  * page. Cleanup or a new LV after the still page can reuse the widget. */
 reset();standby_mode=1;assert(edge(1)==1&&!requests);standby_mode=2;
 assert(edge(1)==1&&!requests&&edge(0)==1&&edge(1)==1&&requests==1&&edge(0)==1);++cases;
 for(unsigned origin=0;origin<3;++origin){
  reset();standby_mode=origin==2?2:1;
  if(origin)current_lv=0;
  assert(edge(1)==1&&edge(1)==1&&!requests);
  if(!origin)iq4_f4_shutter_ui_cleanup_62(lv);
  standby_mode=2;current_lv=(uintptr_t)lv;
  assert(edge(1)==1&&edge(1)==1&&requests==1&&edge(0)==1);++cases;
 }
 /* Native presses from before the pause retain their own release. */
 reset();admission=0;assert(edge(1)==0);standby_mode=2;
 assert(edge(0)==0&&edge(1)==1&&edge(0)==1&&requests==2);++cases;
 /* Pause during page transition still protects the recognized still key;
  * without an exact LV identity it must not dispatch a video action. */
 reset();standby_mode=2;current_lv=0;
 assert(edge(1)==1&&edge(0)==1&&!requests);++cases;
 reset();standby_mode=2;current_lv=0;
 assert(edge(1,(uintptr_t)ready)==0&&!requests);++cases;
 /* XT body capture-button event is software forwarding, never PC-sync. */
 reset();standby_mode=1;assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==1&&requests==0&&ui_reads==0);
 standby_mode=0;admission=0;assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==0&&requests==1&&ui_reads==0);++cases;
 /* XT uses scalar mode/controller state only, never UI pointers. Paused
  * unarmed still is blocked; armed video/stop and later Original are usable. */
 reset();standby_mode=2;admission=0;
 assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==1&&requests==1&&ui_reads==0&&standby_mode==2);
 assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,0,(uintptr_t)self)==0&&requests==1);
 admission=1;assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==1&&requests==2&&last_source==2&&ui_reads==0);
 standby_mode=0;admission=0;assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==0&&requests==3&&ui_reads==0);++cases;
 reset();standby_mode=2;throw_video=1;
 assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==1&&requests==1&&ui_reads==0&&standby_mode==2);
 standby_mode=0;assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==0&&requests==2&&ui_reads==0);++cases;
 /* Paused mode does not broaden the physical adapter's original identity. */
 reset();standby_mode=2;put<uint8_t>(tool,0xc0,1);
 assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==0&&!requests&&!ui_reads);++cases;
 /* Zero releases not paired to a consumed press preserve original cleanup. */
 reset();standby_mode=1;assert(edge(0)==0&&requests==0);++cases;
 /* A second press cancels only the admitted delay and consumes its paired
  * release. No still/video request leaks after the timer retires or page moves. */
 reset();current_lv=0;delay_phase=1;
 assert(edge(1)==1&&edge(1)==1&&delay_requests==2&&!requests);
 delay_phase=0;assert(edge(0)==1&&edge(0)==0&&!requests);++cases;
 reset();delay_phase=1;assert(edge(1)==1&&!requests);
 delay_phase=0;assert(edge(1)==1&&requests==1&&edge(0)==1);++cases;
 reset();delay_phase=1;standby_mode=1;
 assert(edge(1)==1&&delay_requests==1&&!requests&&edge(0)==1);++cases;
 reset();delay_phase=1;admission=0;
 assert(iq4_f4_xt_forward_62((uintptr_t)group+0xe0,1,(uintptr_t)self)==1&&delay_requests==1&&!requests&&!ui_reads);++cases;
 reset();delay_phase=1;assert(edge(1,(uintptr_t)ready)==0&&!delay_requests&&!requests);++cases;
 /* An FA tool Start is not the global RemoteCapture property. Resolve its
  * current exact tool alias, swallow cancel/release and preserve the next
  * native Start even when the old page lost its release. */
 reset();current_lv=0;tool_alias=1;delay_phase=1;
 assert(edge(1,(uintptr_t)group+0x290)==1&&delay_requests==1&&!requests);
 assert(edge(1,(uintptr_t)group+0x290)==1&&delay_requests==2);
 delay_phase=0;assert(edge(0,(uintptr_t)group+0x290)==1);++cases;
 reset();current_lv=0;tool_alias=1;delay_phase=1;assert(edge(1,(uintptr_t)group+0x290)==1);
 delay_phase=0;assert(edge(1,(uintptr_t)group+0x290)==0&&edge(0,(uintptr_t)group+0x290)==0);++cases;
 reset();current_lv=0;tool_alias=0;delay_phase=1;assert(edge(1,(uintptr_t)group+0x290)==0&&!delay_requests);++cases;
 for(unsigned missed=0;missed<2;++missed){
  reset();current_lv=0;tool_alias=2;delay_phase=1;
  if(missed)assert(edge(1)==1);
  delay_phase=2;
  assert(edge(1)==0&&delay_requests==missed+1&&delay_phase==1);
  assert(edge(0)==0&&edge(1)==1&&edge(0)==1&&delay_requests==missed+2);++cases;
 }
 printf("%u focused shutter cases passed; native getters/controller admission are boundary fixtures\n",cases);
}
