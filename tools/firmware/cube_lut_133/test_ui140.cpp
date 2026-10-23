#define IQ4_LUT_UI_HOST140
#include "lut.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include "ui140.inc"
namespace {
alignas(16) unsigned char queue140[0x1d0],entry140[0x88],menus140[6][0x118];
uintptr_t owner140;unsigned queued140,refresh140,menu_events140,visible140=1,extent140=1;
bool fail_registration140,throw_notify140,throw_refresh140;
template<class T>static void set140(void*p,size_t off,T v){memcpy((char*)p+off,&v,sizeof v);}
static bool within140(uintptr_t p,size_t n,const void*base,size_t bytes){auto b=(uintptr_t)base;return p>=b&&p-b<=bytes&&n<=bytes-(p-b);}
static uintptr_t current140(){return owner140;}
static void lock140(uintptr_t p){assert(p==0xf553c0);}
static int unlock140(uintptr_t p){assert(p==0xf553c0);return 0;}
static void event_ctor140(void*p,const char*){set140(p,0,uintptr_t(0xc237a0));}
static void observer_ctor140(void*p,const char*n,uintptr_t q){auto*o=(LutObserver140*)p;o->queue=q;o->name=n;}
static void subscribe140(void*o,void*e){
 if(fail_registration140)return;
 const auto head=(uintptr_t)queue140+0x78,node=(uintptr_t)entry140+0x68;
 set140(entry140,8,(uintptr_t)e);set140(entry140,0x30,(uintptr_t)queue140);set140(entry140,0x40,(uintptr_t)o);
 set140(entry140,0x68,uintptr_t(0xc23cb8));set140(entry140,0x70,head);set140(entry140,0x78,head);set140(entry140,0x80,(uintptr_t)entry140);
 set140(queue140,0x80,node);set140(queue140,0x88,node);
}
static void notify140(void*p){
 if(throw_notify140)throw std::runtime_error("native notification failed");
 if(p==ui_wake140.event){++queued140;return;}
 assert(owner140==(uintptr_t)queue140);
 bool known=false;for(auto&m:menus140)if(p==m+0x60)known=true;
 assert(known);++menu_events140;extent140=visible140;
}
static void refresh_all140(){++refresh140;for(auto&m:menus140)iq4_lut_ui_menu_changed_140(m);if(throw_refresh140)throw std::runtime_error("UI listener failed");}
static void drain140(){while(queued140){--queued140;ui_notified140(&ui_wake140.observer,ui_wake140.event);}}
static void reset140(){ui_wake140={};memset(queue140,0,sizeof queue140);memset(entry140,0,sizeof entry140);
 owner140=(uintptr_t)queue140;queued140=refresh140=menu_events140=0;visible140=extent140=1;
 fail_registration140=throw_notify140=throw_refresh140=false;
 set140(queue140,0,uintptr_t(0xb91f48));set140(queue140,0x80,(uintptr_t)queue140+0x78);set140(queue140,0x88,(uintptr_t)queue140+0x78);
}
}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
 if(p==0xf553d0&&n==4){uint32_t v=1;memcpy(out,&v,n);return 1;}
 if(p==0xf553a8&&n==8){uintptr_t v=0x10000;memcpy(out,&v,n);return 1;}
 if(within140(p,n,queue140,sizeof queue140)||within140(p,n,entry140,sizeof entry140)||within140(p,n,&ui_wake140,sizeof ui_wake140)){
  memcpy(out,(void*)p,n);return 1;}return 0;
}
extern "C" uintptr_t iq4_lut_ui_test_target_140(uintptr_t a){switch(a){
 case 0x710b0c:return (uintptr_t)current140;case 0x71242c:return (uintptr_t)lock140;case 0x40a730:return (uintptr_t)unlock140;
 case 0x70f12c:return (uintptr_t)event_ctor140;case 0x70fe3c:return (uintptr_t)observer_ctor140;
 case 0x70fed8:return (uintptr_t)subscribe140;case 0x70f2f8:return (uintptr_t)notify140;default:assert(false);return 0;}}
int main(){
 reset140();iq4_lut_ui_changed_140();assert(!queued140);
 assert(iq4_lut_ui_bind_140(refresh_all140)&&iq4_lut_ui_bind_140(refresh_all140));assert(ui_registered140()==1);
 // A card page opened during scanning has a one-row extent. Completion is
 // produced on JPEG worker; only subsequent native UI dispatch expands it.
 owner140=0x1234;visible140=8;iq4_lut_ui_changed_140();assert(queued140==1&&!refresh140&&extent140==1);
 iq4_lut_ui_menu_changed_140(menus140[0]);assert(!menu_events140);
 drain140();assert(!refresh140&&extent140==1); // wrong-thread dispatch is rejected
 iq4_lut_ui_changed_140();owner140=(uintptr_t)queue140;drain140();
 assert(refresh140==1&&menu_events140==6&&extent140==8);
 // Shrinking a list, settings/checkmarks and failed imports use the same event.
 visible140=1;iq4_lut_ui_changed_140();drain140();assert(extent140==1&&menu_events140==12);
 ui_notified140(nullptr,ui_wake140.event);ui_notified140(&ui_wake140.observer,nullptr);assert(refresh140==2);
 throw_notify140=true;iq4_lut_ui_changed_140();assert(!queued140);throw_notify140=false;
 throw_refresh140=true;iq4_lut_ui_changed_140();drain140();assert(refresh140==3); // exception contained
 reset140();owner140=0x1234;assert(!iq4_lut_ui_bind_140(refresh_all140)&&!ui_wake140.attempted);
 owner140=(uintptr_t)queue140;fail_registration140=true;assert(!iq4_lut_ui_bind_140(refresh_all140));
 iq4_lut_ui_changed_140();assert(!queued140&&!refresh140);
 puts("PASS LUT native queue bridge: resident registration, worker-only enqueue, UI-only refresh, scroll expansion/shrink, all menu updates, wrong source/thread and exception containment");
}
