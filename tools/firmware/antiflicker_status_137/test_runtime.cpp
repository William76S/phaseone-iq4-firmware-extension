#define IQ4_FLICKER_HOST137
#include "runtime.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <stdexcept>
struct Block{uintptr_t address;size_t size;};static std::vector<Block> blocks;
static unsigned layouts,appends,subscribes,notifications,destroys,invalidates,stage=100;
static bool bad_slot157,original_throw,fail_allocation,wrong_thread,bad_pins;
static uintptr_t current;
static void*make(size_t n){auto*p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
 for(auto b:blocks)if(p>=b.address&&n<=b.size&&p-b.address<=b.size-n){memcpy(out,(void*)p,n);return 1;}
 for(auto b:flicker_pins137)if(p>=b.va&&n<=b.size&&p-b.va<=b.size-n){memcpy(out,b.bytes+p-b.va,n);if((bad_pins&&p==flicker_pins137[0].va)||(bad_slot157&&p==0xb84798))((char*)out)[0]^=1;return 1;}
 return 0;
}
extern "C" uint32_t iq4_extensions_installation_stage_02(){return stage;}
extern "C" int iq4_f4_menu_new_03(size_t n,void**out){assert(n==0xa8);if(fail_allocation)return 0;*out=make(n);return 1;}
static uintptr_t ui(){return wrong_thread?0:current;}
static void layout(void*,void*,void*){++layouts;if(original_throw)throw 137;}
static void ctor(void*p,int w,int h,void*font,unsigned x,unsigned y){assert(w==64&&h==60&&font&&x==1&&y==1);put((uintptr_t)p,0,uintptr_t(0xb846f0));put((uintptr_t)p,0x38,w);put((uintptr_t)p,0x3c,h);}
static void font(void*p,unsigned id){assert(id==3);put((uintptr_t)p,0x9c,id);}
static bool throw_text157,throw_invalidate157;
static void (*during_text157)();
static void invalidate(void*,unsigned n){assert(!n);if(throw_invalidate157)throw 137;++invalidates;}
static void text(void*p,const char*s){
 assert(same<uintptr_t>((uintptr_t)p,0xb846f0));
 if(throw_text157)throw 137;
 put((uintptr_t)p,0x80,(uintptr_t)s);invalidate(p,0);
 if(during_text157){auto callback=during_text157;during_text157=nullptr;callback();}
}
static void append(uintptr_t parent,void*p){++appends;put((uintptr_t)p,8,parent);}
static bool change_before_subscription157;
static unsigned fail_subscription157;
static void subscribe(uintptr_t o,uintptr_t e){
 auto*slot=find(o-0xa0);assert(slot&&e);
 if(fail_subscription157&&!--fail_subscription157)throw std::bad_alloc();
 if(change_before_subscription157){
  change_before_subscription157=false;
  put(slot->camera,0x2560+0xc0,60u);put(slot->xf,0x1c88+0xc0,60u);
 }
 ++subscribes;
}
static unsigned getter(uintptr_t e){unsigned v=0;assert(read(e+0xc0,&v,4));return v;}
static void notification(uintptr_t,void*){++notifications;}
static void destroy(void*p){assert(!find((uintptr_t)p));++destroys;}
extern "C" uintptr_t flicker137_target(uintptr_t pc){switch(pc){
 case 0x55227c:return (uintptr_t)layout;case 0x710b0c:return (uintptr_t)ui;
 case 0x4ad164:return (uintptr_t)ctor;case 0x457b58:return (uintptr_t)font;
 case 0x457b10:return (uintptr_t)text;case 0x4d09b4:return (uintptr_t)append;
 case 0x70fed8:return (uintptr_t)subscribe;case 0x4ac06c:return (uintptr_t)invalidate;
 case 0x587390:case 0x453240:case 0x41497c:case 0x495448:case 0x414b28:return (uintptr_t)getter;
 case 0x552ba8:return (uintptr_t)notification;case 0x55448c:case 0x5544e0:return (uintptr_t)destroy;
 default:assert(false);return 0;}}
struct Fixture{
 uintptr_t bar=(uintptr_t)make(0x130),left=(uintptr_t)make(0x230),right=(uintptr_t)make(0x230),sd=(uintptr_t)make(0xa0),
 config=(uintptr_t)make(0x40),context=(uintptr_t)make(0x100),camera=(uintptr_t)make(0x2640),xf=(uintptr_t)make(0x1d68),
 style=(uintptr_t)make(0x30),fonts=(uintptr_t)make(0x10),queue=(uintptr_t)make(0x200);
 Fixture(){
  put(bar,0,uintptr_t(0xba8328));put(bar,0xa0,uintptr_t(0xba8488));put(bar,0xa8,queue);put(bar,0xe8,sd);put(bar,0x128,config);put(bar,0x118,style);put(bar,0x120,context);
  put(bar,0x38,800);put(bar,0x3c,60);put(left,0,uintptr_t(0xb8b5d8));put(left,8,bar);put(sd,0,uintptr_t(0xb848f0));put(sd,8,left);
  put(config,0x30,4u);put(config,0x18,6u);put(context,0x20,camera);put(context,0x40,xf);put(style,0x10,fonts);put(queue,0,uintptr_t(0xb91f48));current=queue;
  put(camera,0x2560,uintptr_t(0xbb2218));put(camera,0x828,uintptr_t(0xbb3a78));put(camera,0x748,uintptr_t(0xbb3c18));put(camera,0x670,uintptr_t(0x9f18e0));
  put(xf,0,uintptr_t(0xbd5758));put(xf,0x1bb0,uintptr_t(0x9f18e0));put(xf,0x1c88,uintptr_t(0x9f1c50));
  set({50,2,0,0,1,50});
 }
 void set(Values v){put(camera,0x2620,v.frequency);put(camera,0x8e8,v.shutter);put(camera,0x730,v.tech_es);put(camera,0x808,v.camera_type);put(xf,0x1c70,v.xf_enabled);put(xf,0x1d48,v.xf_frequency);}
 void start(){iq4_antiflicker_status_layout_137((void*)bar,(void*)left,(void*)right);}
 void event(unsigned i){auto*s=find(bar);assert(s);notify((void*)(bar+0xa0),(void*)s->events[i]);}
 const char*caption(){uintptr_t p=0;assert(find(bar)&&find(bar)->label&&read((uintptr_t)find(bar)->label+0x80,&p,8));return (const char*)p;}
 void color(unsigned r,unsigned g,unsigned b){unsigned char actual[4];assert(read((uintptr_t)find(bar)->label+0x8c,actual,4));assert(actual[0]==255&&actual[1]==r&&actual[2]==g&&actual[3]==b);}
};
int main(int argc,char**argv){
 if(argc>1&&strcmp(argv[1],"bad-slot")==0){bad_slot157=true;Fixture f;f.start();assert(layouts==1&&!find(f.bar)&&!appends);goto done;}
 if(argc>1&&strcmp(argv[1],"bad-pins")==0){bad_pins=true;Fixture f;f.start();assert(layouts==1&&!find(f.bar)&&!appends);goto done;}
 {
  Fixture f;f.start();assert(layouts==1&&appends==1&&subscribes==6&&!strcmp(f.caption(),"50Hz"));f.color(255,255,0);
  auto*s=find(f.bar);assert(s&&same<uintptr_t>((uintptr_t)s->label+8,f.left));
  const unsigned before=invalidates;f.event(0);assert(invalidates==before);
  f.set({60,2,0,0,1,60});f.event(0);assert(!strcmp(f.caption(),"60Hz"));f.color(255,255,0);
  f.set({60,1,0,0,1,60});f.event(1);assert(!strcmp(f.caption(),"60Hz"));f.color(0,174,239);assert(invalidates==before+2);
  f.set({60,1,0,0,0,60});f.event(4);assert(!*f.caption());
  f.set({50,1,1,3,0,0});f.event(2);assert(!strcmp(f.caption(),"50Hz"));f.color(255,255,0);
  f.set({50,1,0,3,1,60});f.event(2);assert(!*f.caption());
  f.set({0,2,0,0,1,60});f.event(0);assert(!*f.caption()); // In ES, do not mislabel a stale XF value as enabled ES.
  f.set({50,1,0,0,1,60});f.event(4);assert(!strcmp(f.caption(),"60Hz"));f.color(0,174,239);
  f.set({0,1,0,0,1,77});f.event(5);assert(!*f.caption());
  f.set({50,99,0,0,1,50});f.event(1);assert(!*f.caption());
  f.set({50,2,0,0,1,50});wrong_thread=true;f.event(0);assert(!*f.caption());wrong_thread=false;f.event(0);assert(!strcmp(f.caption(),"50Hz"));
  for(unsigned type=0;type<4;++type) {
   f.set({50,1,0,type,1,60});f.event(3);
   assert(type==0?!strcmp(f.caption(),"60Hz"):!*f.caption());
   f.set({50,2,0,type,1,60});f.event(1);
   assert(!strcmp(f.caption(),"50Hz"));f.color(255,255,0);
  }
  notify((void*)(f.bar+0xa0),(void*)0x1234);assert(notifications==1);
  for(unsigned failure=0;failure<2;++failure){
   throw_text157=!failure;throw_invalidate157=failure;
   const unsigned start=invalidates;
   f.set({50,1,0,0,1,50});f.event(1);
   throw_text157=throw_invalidate157=false;
   f.set({50,2,0,0,1,50});f.event(1);f.color(255,255,0);
   assert(invalidates==start+1);
  }
  static Fixture*target;target=&f;
  during_text157=[](){target->set({50,2,0,0,1,50});target->event(1);};
  const auto before_nested=invalidates;
  f.set({50,1,0,0,1,50});f.event(1);f.color(255,255,0);
  assert(!during_text157&&invalidates==before_nested+2);
  f.set({50,1,0,0,1,50});f.event(1);f.color(0,174,239);assert(invalidates==before_nested+3);
  f.start();assert(appends==1&&subscribes==6); // No duplicate child/subscription.
  complete_observer((void*)(f.bar+0xa0));assert(!find(f.bar)&&destroys==1);
 }
 {Fixture f;change_before_subscription157=true;f.start();
  assert(!change_before_subscription157&&!strcmp(f.caption(),"60Hz"));
  complete_observer((void*)(f.bar+0xa0));}
 for(unsigned fail=1;fail<=6;++fail){
  Fixture f;fail_subscription157=fail;const auto before=invalidates;f.start();
  auto*s=find(f.bar);assert(s&&!s->label&&!fail_subscription157);
  f.set({60,1,0,0,1,60});if(fail>1)f.event(0);
  f.set({60,2,0,0,1,60});if(fail>2)f.event(1);
  assert(!s->label&&invalidates==before);
  complete_observer((void*)(f.bar+0xa0));assert(!find(f.bar));
 }
 for(unsigned failure=0;failure<5;++failure){Fixture f;const auto n=appends;
  if(failure==0)put(f.sd,8,f.right);if(failure==1)put(f.config,0x18,5u);if(failure==2)stage=99;
  if(failure==3)put(f.camera,0x2560,uintptr_t(0));if(failure==4)wrong_thread=true;
  f.start();assert(!find(f.bar)&&appends==n);stage=100;wrong_thread=false;
 }
 {Fixture f;fail_allocation=true;f.start();assert(find(f.bar)&&!find(f.bar)->label);deleting((void*)f.bar);assert(!find(f.bar));fail_allocation=false;}
 {Fixture f;original_throw=true;bool caught=false;try{f.start();}catch(int n){caught=n==137;}assert(caught&&!find(f.bar));original_throw=false;}
 puts("PASS status: original layout, after-SD ownership, 50/60/Off, native XF blue and ES yellow, same-frequency recolour, queued updates, invalid input, native destruction and refusal");
 done:for(auto b:blocks)free((void*)b.address);
}
