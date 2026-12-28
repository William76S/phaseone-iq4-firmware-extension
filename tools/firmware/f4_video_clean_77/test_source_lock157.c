#include <stdio.h>
#include <assert.h>
#define iq4_f4_native_tid_02 fake_tid
#define iq4_f4_native_current_02 fake_current
#define iq4_f4_native_mutex_unlock_02 fake_unlock
#define IQ4_F4_SOURCE_SYNTHETIC_HOST 1
#include "source.c"
int mode, locks, unlocks;
uint64_t fake_tid(void){return 1;}
int fake_current(uintptr_t *p){*p=0x20000;return 1;}
int fake_unlock(uintptr_t a,int *v){assert(a==0xf553c0);++unlocks;*v=mode==2;return 1;}
static int memory(void *ctx,uintptr_t a,void *out,size_t n){
 (void)ctx;
 uintptr_t q=0x20000,m=0x30000,d=0x40000,l=0x50000,acc=0x60000,e=0x70000;
 const uintptr_t table[][2]={{q,0xb91f48},{q+0x1c8,m},{m,0xb8f358},{m+8,q},
 {q+0x9b8,d},{m+0x790,d},{q+0x8c0,l},{l,0xb9a9d8},{d+0x118,acc},{l+0x108,acc},
 {acc,0xc07da8},{acc+8,e},{e+0x640,0x9f1988},{e+0x6d8,0x80000},{0xf553d0,1},
 {0xf553a8,1},{q+0x80,q+0x78},{q+0x88,q+0x78}};
 for(size_t i=0;i<sizeof(table)/sizeof(*table);++i)if(table[i][0]==a){
  assert(n==4||n==8);memcpy(out,&table[i][1],n);return 1;}
 assert(0);return 0;
}
int main(void){
 Source s={.magic=MAGIC,.read=memory,.ui_tid=1,.count=2,.constructed=1,.control_attached=1,.control_constructed=1};
 assert(owner(&s,&s.owner)&&on_ui(&s)&&triple(&s)==0&&locks==1&&unlocks==1);
 for(mode=1;mode<=2;mode++){
  s.hold=0;locks=unlocks=0;
  int a=iq4_f4_source_attach_on_ui_02(&s);
  int b=iq4_f4_source_stop_on_ui_02(&s);
  int c=iq4_f4_source_fence_02(&s);
  int d=iq4_f4_source_attach_on_ui_02(&s);
  printf("mode=%s attach=%d stop=%d fence=%d hold=%u next_attach=%d locks=%d unlocks=%d\n",mode==1?"throw":"unlock_error",a,b,c,s.hold,d,locks,unlocks);
  assert(a==IQ4_F4_SRC_HOLD&&b==a&&c==a&&s.hold&&d==a&&locks==1&&unlocks==(mode==2?1:0));
 }
}
