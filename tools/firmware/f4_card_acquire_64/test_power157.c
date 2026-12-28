#define IQ4_CARD_HOST_TEST117
#include "card.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned char device[2][0x400],regrow[2][32],fsobj[2][0x120];
static uintptr_t ui_id=0x408000,vt=0xb91f48,head_id,tail_id;
static int req,rel,registered,opened,failroot,failclose,remount,aux_err;
static int fds[8],transition157,bad_read157,peer_change157;
#define PUT(base,off,value) do{__typeof__(value) v_=(value);memcpy((base)+(off),&v_,sizeof(v_));}while(0)
static int readmem(void*x,uintptr_t p,void*out,size_t n){(void)x;
#define MAP(base,src,len) if(p>=(base)&&n<=(len)&&p-(base)<=(len)-n){memcpy(out,(const unsigned char*)(src)+(p-(base)),n);return 1;}
 for(int k=0;k<2;k++){
  const struct F3Signature05* s=k?mode_windows64:f3_signatures05;
  size_t count=(k?sizeof mode_windows64:sizeof f3_signatures05)/sizeof(*s);
  for(size_t i=0;i<count;i++){MAP(s[i].va,s[i].data,s[i].size)}
  MAP(0xf55cb8u+(11+k)*32,regrow[k],32)
  if(peer_change157&&p==(uintptr_t)(device[k]+0x17c)&&n==4){
   memcpy(out,device[k]+0x17c,n);
   device[k][0x17c]^=1;
   peer_change157=0;
   return 1;
  }
  if(p==(uintptr_t)(device[k]+0x320)&&n==4){
   if(bad_read157)return 0;
   memcpy(out,device[k]+0x320,n);
   if(transition157&&!--transition157)PUT(device[k],0x320,1u);
   return 1;
  }
  MAP((uintptr_t)device[k],device[k],sizeof device[k])
  MAP((uintptr_t)fsobj[k],fsobj[k],sizeof fsobj[k])
 }
 MAP(0x41fc5e8,&head_id,8) MAP(0x41fc5f0,&tail_id,8) MAP(ui_id,&vt,8)
 return 0;
}
static uintptr_t current(void*x){(void)x;return ui_id;}
static enum F3CardOutcome05 reg(void*x,uintptr_t d,const char*s,uint32_t*slot){
 (void)x;*slot=31; registered++; PUT((unsigned char*)d,0x70+31*8,(uintptr_t)s); return F3_CARD_OK;}
static enum F3CardOutcome05 getbit(void*x,uintptr_t d,uint32_t i,uint32_t*m){
 (void)x;assert(i==31); req++; PUT((unsigned char*)d,0x17c,1u<<i); *m=2;return F3_CARD_OK;}
static enum F3CardOutcome05 clearbit(void*x,uintptr_t d,uint32_t i,uint32_t*m){
 (void)x;assert(i==31&&!opened); rel++;
 uint32_t mask;memcpy(&mask,(unsigned char*)d+0x17c,4);
 PUT((unsigned char*)d,0x17c,mask&~(1u<<i)); *m=0;return F3_CARD_OK;}
#define R(v) (struct F3SysResult){(v),0}
static struct F3SysResult fd(int mount){for(int i=0;i<8;i++)if(!fds[i]){fds[i]=mount;opened++;return R(i);}abort();}
static struct F3SysResult parent(void){return fd(1);}
static struct F3SysResult openroot(const char*p){if(failroot&&opened==1)return R(-1);return fd((strstr(p,"sdcard")?2:3)+remount);}
static struct F3SysResult mountid(int d,uint64_t*out,int*aux){assert(fds[d]);if(aux_err){*aux=9;return R(-1);}*out=fds[d];return R(0);}
static struct F3SysResult statfd(int d,struct F3FdStat*s){assert(fds[d]);*s=(struct F3FdStat){.mode=0040000,.inode=1,.device=2};return R(0);}
static struct F3SysResult closefd(int d){assert(fds[d]);if(failclose&&d==1)return R(-1);fds[d]=0;opened--;return R(0);}
static struct F3Card05 c;
static int start(unsigned i){memset(&c,0,sizeof c);unsigned id=10+i;
 return f3_card_request_06(&c,&(struct F3CardRead05){0,readmem},&(struct F3LeaseCalls05){0,reg,0,clearbit},
    &(struct F3CardIo05){openroot,parent,mountid,statfd,closefd},&(struct F3TryCalls06){0,current,getbit},id,id);}
int main(int argc,char**argv){int scenario=argc>1?atoi(argv[1]):0;head_id=(uintptr_t)device[0];tail_id=(uintptr_t)device[1];
 for(unsigned k=0;k<2;k++){PUT(device[k],0,(uintptr_t)0xdb6628);PUT(device[k],0x68,(uintptr_t)(k?0x9f3fe8:0x9f4000));PUT(device[k],0x170,k?0:tail_id);
  PUT(regrow[k],0,10u+k);PUT(regrow[k],24,2u);PUT(regrow[k],16,(uintptr_t)fsobj[k]);PUT(fsobj[k],0,(uintptr_t)0xd91450);
  strcpy((char*)fsobj[k]+0x15,k?"/run/media/xqdcard/":"/run/media/sdcard/");}
 assert(start(0)==F3_CARD_PENDING_06);assert(f3_card_cancel_pending_06(&c)==F3_CARD_FAIL&&c.state==3&&!sole_task&&rel==1);
 PUT(device[0],0x320,1u);PUT(device[1],0x320,1u);failroot=1;assert(start(0)==F3_CARD_FAIL&&!opened&&!sole_task&&rel==2);failroot=0;
 for(int i=0;i<50;i++){assert(start(i%2)==F3_CARD_OK&&opened==2);assert(f3_card_valid_05(&c));assert(f3_card_close_dirs_05(&c)==F3_CARD_OK&&!opened);assert(f3_card_release_requests_05(&c)==F3_CARD_OK&&!sole_task&&c.state==3);}
 assert(registered==2&&rel==52&&req==52);
 for(unsigned i=0;i<2;++i){
  PUT(device[i],0x320,2u);
  assert(start(i)==F3_CARD_PENDING_06);
  /* Another registered client powers on while our slot stays held. */
  PUT(device[i],0x70,(uintptr_t)"OtherClient");
  transition157=peer_change157=1;
  assert(f3_card_poll_06(&c)==F3_CARD_PENDING_06&&!c.hold&&c.state==6&&!opened&&!peer_change157);
  assert(f3_card_poll_06(&c)==F3_CARD_OK&&opened==2&&f3_card_valid_05(&c));
  assert(f3_card_finish_05(&c)==F3_CARD_OK&&!opened&&!sole_task);
  uint32_t mask;memcpy(&mask,device[i]+0x17c,4);assert(mask==1);
  PUT(device[i],0x17c,0u);
  PUT(device[i],0x70,(uintptr_t)0);
 }
 assert(registered==2&&rel==54&&req==54);
 if(scenario>=4){
  PUT(device[1],0x320,2u);
  assert(start(1)==F3_CARD_PENDING_06);
  if(scenario==4)PUT(device[1],0x320,3u);
  if(scenario==5)bad_read157=1;
  if(scenario==6)PUT(device[1],0x17c,0u);
  assert(f3_card_poll_06(&c)==F3_CARD_UNKNOWN&&c.hold&&c.state==4&&!opened);
  assert(sole_task==(uintptr_t)&c&&rel==54&&req==55);
  puts("PASS pending power invalid sample, read or client ownership loss held");return 0;
 }
 assert(start(1)==F3_CARD_OK);
 if(scenario==1){remount=10;assert(!f3_card_valid_05(&c));}
 else if(scenario==2){failclose=1;assert(f3_card_close_dirs_05(&c)==F3_CARD_UNKNOWN);}
 else if(scenario==3){assert(f3_card_close_dirs_05(&c)==F3_CARD_OK);ui_id++;assert(f3_card_release_requests_05(&c)==F3_CARD_UNKNOWN);}
 else {aux_err=1;assert(!f3_card_valid_05(&c)&&c.aux_fd==9);}
 assert(c.hold&&c.state==4&&sole_task==(uintptr_t)&c&&rel==54&&req==55);printf("PASS terminal case %d, 50 cycles + pending cancellation + second open failure\n",scenario);
}
