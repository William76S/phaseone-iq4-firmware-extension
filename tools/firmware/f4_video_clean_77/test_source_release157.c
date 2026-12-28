#include <stdio.h>
#include <assert.h>
#define IQ4_F4_SOURCE_SYNTHETIC_HOST 1
#include "source.c"
static Source s;
static unsigned char rgb[12]={3,5,7},bytes[24];
static unsigned id,slot,tid,locks,unlocks,wakes,posts,subscribed,mode,fail_id_once;
static const uintptr_t q=0x20000,m=0x30000,d=0x40000,l=0x50000,acc=0x60000,e=0x70000,vb=0x72170,head=0x20078,node=0x90168,rec=0x90100;
static const uint64_t size=UINT64_C(0x200000002);
static unsigned t;
uint64_t iq4_f4_native_tid_02(void){return tid;}
uint64_t iq4_f4_native_clock_02(void){
 if(mode==4){tid=2;assert(iq4_f4_source_request_stop_02(&s)==IQ4_F4_SRC_PENDING);assert(iq4_f4_source_fence_02(&s)==IQ4_F4_SRC_PENDING);tid=1;}
 return ++t;
}
int iq4_f4_native_current_02(uintptr_t *p){*p=q;return 1;}
int iq4_f4_native_lock_02(uintptr_t a,int32_t c,uintptr_t *v){assert(tid==1&&a==acc&&!c&&slot==4);++locks;slot=0;*v=(uintptr_t)rgb;return 1;}
int iq4_f4_native_size_02(uintptr_t a,uint64_t *v){assert(a==acc&&!slot);if(mode==1)return 0;*v=size;return 1;}
int iq4_f4_native_id_02(uintptr_t a,uint32_t *v){assert(a==acc&&!slot);if(mode==2)return 0;*v=id;return 1;}
int iq4_f4_native_unlock_02(uintptr_t a,int32_t c,int *v){assert(tid==1&&a==acc&&!c&&!slot);++unlocks;if(mode==3)return 0;*v=1;slot=4;return 1;}
int iq4_f4_native_event_notify_02(void*p){assert(p==s.control_event);++posts;return 1;}
int iq4_f4_native_queue_lock_05(uintptr_t p){assert(p==0xf553c0&&tid==1);return 1;}
int iq4_f4_native_mutex_unlock_02(uintptr_t p,int*v){assert(p==0xf553c0&&tid==1);*v=0;return 1;}
int iq4_f4_native_subscribe_02(void*p,uintptr_t ev){assert(!subscribed&&p==&s.observer&&ev==e+0x640);subscribed=1;return 1;}
int iq4_f4_native_unsubscribe_02(void*p,uintptr_t ev){assert(subscribed&&p==&s.observer&&ev==e+0x640);subscribed=0;return 1;}
int iq4_f4_native_construct_observer_02(void*p,const char*n,uintptr_t a){(void)p;(void)n;(void)a;assert(0);return 0;}
int iq4_f4_native_event_construct_02(void*p,const char*n){(void)p;(void)n;assert(0);return 0;}
static int memory(void *ctx,uintptr_t a,void *out,size_t n){
 (void)ctx;
 if(a==vb+0xf4&&fail_id_once){fail_id_once=0;return 0;}
 if(a==node){uintptr_t fields[]={0xc23cb8,head,head,rec};assert(subscribed&&n==sizeof fields);memcpy(out,fields,n);return 1;}
 if(a==vb){uint32_t map[]={0,1,2,255};assert(n==sizeof map);memcpy(out,map,n);return 1;}
 const uintptr_t table[][2]={{q,0xb91f48},{q+0x1c8,m},{m,0xb8f358},{m+8,q},
 {q+0x9b8,d},{m+0x790,d},{q+0x8c0,l},{l,0xb9a9d8},{d+0x118,acc},{l+0x108,acc},
 {acc,0xc07da8},{acc+8,e},{e+0x640,0x9f1988},{e+0x6d8,0x80000},{0xf553d0,1},
 {0xf553a8,1},{head+8,subscribed?node:head},{head+16,subscribed?node:head},
 {rec+8,e+0x640},{rec+0x30,q},{rec+0x40,(uintptr_t)&s.observer},
 {l+0x100,0},{l+0x104,1},{l+0x188,0},{l+0x1c0,0},{acc+0xb0,0},{acc+0xb8,0xb9a4e0},
 {vb+0xe8,slot},{vb+0xe4,0},{vb+0xf4,id},{vb+0x10,(uintptr_t)rgb},{vb+0x50,size},
 {vb+0xd0,2},{vb+0xd4,2},{vb+0xd8,12},{vb+0xfc,3}};
 for(size_t i=0;i<sizeof(table)/sizeof(*table);++i)if(table[i][0]==a){
  assert(n==1||n==4||n==8);memcpy(out,&table[i][1],n);return 1;}
 assert(0);return 0;
}
static int page(void*p){(void)p;return 1;}
static void wake(void*p){(void)p;assert(slot==4);++wakes;}
static void start(void){
 Iq4F4FrameMetadata02 now;
 assert(iq4_f4_source_attach_on_ui_02(&s)==0);
 assert(iq4_f4_source_measure_on_ui_02(&s,&now)==0);
 assert(iq4_f4_source_start_on_ui_02(&s,&now)==0);
}
static void fixture(void){
 mode=locks=unlocks=wakes=posts=subscribed=fail_id_once=0;slot=4;tid=1;id=10;
 s=(Source){.magic=MAGIC,.read=memory,.ui_tid=1,.count=2,.constructed=1,.control_attached=1,.control_constructed=1,.arena=bytes,.slot_bytes=12,.arena_bytes=sizeof bytes,.page_guard=page,.owned_wake=wake};
 s.observer.extension=&s;s.control_observer.extension=&s;
 assert(owner(&s,&s.owner));start();locks=unlocks=0;
}
static void frame(unsigned fault){mode=fault;++id;notified(&s.observer,(void*)s.owner.event);mode=0;}
int main(void){
 for(unsigned fault=1;fault<=3;fault++){
  fixture();frame(fault);
  assert(!wakes&&locks==1&&unlocks==1&&s.slots[0].state==0);
  frame(0);
  printf("failure=%s then healthy callback: locks=%u unlocks=%u hold=%u accepting=%u copied=%u\n",fault==1?"size":fault==2?"id":"unlock",locks,unlocks,s.hold,s.accepting,wakes);
  assert(locks==1&&unlocks==1&&s.hold&&!s.accepting&&!wakes);

 }
 fixture();fail_id_once=1;frame(0);
 printf("single read failure of id after native lock: locks=%u unlocks=%u native_slot=%u hold=%u copied=%u\n",locks,unlocks,slot,s.hold,wakes);
 assert(s.hold&&locks==1&&!unlocks&&!wakes&&slot==0);
 fixture();frame(0);frame(0);frame(0);
 assert(locks==3&&unlocks==3&&wakes==2&&s.status.full==1);
 tid=2;Iq4F4OwnedFrame02 f,stale;assert(iq4_f4_source_worker_claim_02(&s,&f)==0);stale=f;
 tid=1;assert(iq4_f4_source_stop_on_ui_02(&s)==IQ4_F4_SRC_PENDING);assert(!subscribed&&!s.accepting);
 tid=2;assert(iq4_f4_source_worker_release_02(&s,&f)==0);assert(iq4_f4_source_fence_02(&s)==IQ4_F4_SRC_PENDING);
 assert(iq4_f4_source_worker_claim_02(&s,&f)==0);assert(iq4_f4_source_worker_release_02(&s,&f)==0);assert(iq4_f4_source_fence_02(&s)==0);
 tid=1;start();frame(4);assert(!s.accepting&&s.stop_requested&&posts==1&&wakes==3);
 control_notified(&s.control_observer,s.control_event);assert(!subscribed&&iq4_f4_source_fence_02(&s)==IQ4_F4_SRC_PENDING);
 tid=2;assert(iq4_f4_source_worker_claim_02(&s,&f)==0);assert(stale.slot==f.slot&&stale.generation!=f.generation);assert(iq4_f4_source_worker_release_02(&s,&stale)==IQ4_F4_SRC_REJECTED);
 assert(iq4_f4_source_worker_release_02(&s,&f)==0);assert(iq4_f4_source_fence_02(&s)==0);
 tid=1;start();assert(s.accepting&&!s.stop_requested);assert(iq4_f4_source_stop_on_ui_02(&s)==0);
 puts("full, UI stop while borrowed, in-flight worker stop, stale generation rejection, restart PASS");
}
