#include "transport.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdexcept>
#include <string>
#include <vector>
alignas(16) static unsigned char handler[0xa00];
static std::string scenario;
static std::vector<unsigned char> payload;
static std::vector<unsigned char> delivered;
static unsigned opens,writes,closes,aborts;
static const unsigned char *borrowed;
static const char *borrowed_name;
static uintptr_t fs(){return (uintptr_t)handler+0x6c0;}
static void word(size_t o,uintptr_t v){memcpy(handler+o,&v,8);}
static void num(size_t o,uint32_t v){memcpy(handler+o,&v,4);}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n){
 if((scenario=="open_unknown_name"&&p==(uintptr_t)handler+0x8e8)||
    (scenario=="close_unknown_idle"&&p==(uintptr_t)handler+0x968))return 0;
 memcpy(out,(void*)p,n);return 1;
}
extern "C" int tether97_host_pins(){return scenario!="pins";}
extern "C" uintptr_t tether97_host_call(uintptr_t pc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t d,uintptr_t e,uintptr_t f){
 if(pc==0x41497c){assert(a==(uintptr_t)handler+0x738);return 0;}
 if(pc==0x825770){memset((void*)a,0,0x18);*(uintptr_t*)a=0xd90410;return 0;}
 if(pc==0x860358){
  assert(a==fs()&&d==1&&e==1&&f==0);++opens;
  if(scenario=="open_reject")return 0;
  borrowed_name=(char*)c;word(0x8e8,c);num(0x8f4,1);
  if(scenario=="open_throw"||scenario=="open_unknown_name")throw std::runtime_error("open");
  num(0x8f4,2);*(uintptr_t*)(b+8)=a;*(uint32_t*)(b+0x10)=71;*(unsigned char*)(b+0x14)=1;return 1;
 }
 if(pc==0x8258b8){
  ++writes;assert(c>0&&c<=131070);assert(*(uintptr_t*)(a+8)==fs());
  borrowed=(unsigned char*)b;
  assert(borrowed<payload.data()||borrowed>=payload.data()+payload.size());
  assert(!memcmp(borrowed,payload.data()+delivered.size(),c));
  if(scenario=="recursive")assert(iq4_tether_send_jpeg_97(fs(),"nested.JPG",payload.data(),payload.size())==0);
  if(scenario=="write_throw"||scenario=="abort_throw")throw std::runtime_error("write");
  if(scenario=="short")return c-1;
  delivered.insert(delivered.end(),borrowed,borrowed+c);borrowed=nullptr;return c;
 }
 if(pc==0x82580c){
  ++closes;assert(delivered==payload);*(unsigned char*)(a+0x14)=0;num(0x8f4,0);
  if(scenario=="close_throw"||scenario=="close_unknown_idle")throw std::runtime_error("close");
  return scenario!="close_reject";
 }
 if(pc==0x8611a4){
  ++aborts;assert(a==fs());assert(*(unsigned char*)(b+0x14)==1);
  if(scenario=="abort_throw")throw std::runtime_error("abort");
  num(0x8f4,0);return 0; // native Abort result is not a positive End receipt
 }
 assert(!"unknown call");return 0;
}
int main(int argc,char **argv){
 assert(argc==2);scenario=argv[1];word(0,0xda37c0);word(0x6c0,0xda3988);word(0x738,0x9f18e0);
 payload.resize(300000);for(size_t i=0;i<payload.size();++i)payload[i]=(unsigned char)i;
 payload[0]=0xff;payload[1]=0xd8;payload[payload.size()-2]=0xff;payload.back()=0xd9;
 if(scenario=="vt")word(0x6c0,0);
 if(scenario=="not_jpeg")payload[1]=0;
 const char *name=scenario=="path"?"../P123.JPG":"P0000123.JPG";
 int result=iq4_tether_send_jpeg_97(fs(),name,payload.data(),payload.size());
 const bool success=scenario=="ok"||scenario=="recursive";
 assert(result==(int)success);
 const bool poisoned=scenario=="write_throw"||scenario=="short"||scenario=="abort_throw"||
    scenario=="open_throw"||scenario=="open_unknown_name"||scenario=="close_unknown_idle";
 assert(iq4_tether_transport_state_97()==(poisoned?2u:0u));
 if(success){assert(opens==1&&writes==3&&closes==1&&aborts==0);assert(delivered==payload);}
 if(poisoned){
  assert(borrowed_name&&!strcmp(borrowed_name,"P0000123.JPG"));
  if(borrowed)assert(borrowed[0]==0xff&&borrowed[1]==0xd8);
  assert(iq4_tether_send_jpeg_97(fs(),name,payload.data(),payload.size())==0);
 }
 if(scenario=="short"||scenario=="write_throw"||scenario=="abort_throw")assert(closes==0&&aborts==1);
 if(scenario=="path"||scenario=="pins"||scenario=="vt"||scenario=="not_jpeg")assert(opens==0&&writes==0&&closes==0&&aborts==0);
 puts(argv[1]);
}
