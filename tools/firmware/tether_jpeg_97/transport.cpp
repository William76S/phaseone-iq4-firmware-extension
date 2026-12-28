#include "transport.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

namespace {
constexpr uint32_t chunk_size=131070; // native card-copy chunk, 6A1C4C
struct File { uintptr_t vt,fs; uint32_t handle; unsigned char open,written,pad[2]; };
static_assert(sizeof(File)==0x18 && offsetof(File,open)==0x14,"native File ABI");
struct Transfer { File file; char name[65]; unsigned char chunk[chunk_size]; };
static unsigned state;
[[maybe_unused]] static unsigned checked;
static Transfer *retained;
#ifdef IQ4_TETHER_HOST97
extern "C" uintptr_t tether97_host_call(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" int tether97_host_pins(void);
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0,uintptr_t g=0){return tether97_host_call(f,a,b,c,d,e,g);}
static bool pins(){return tether97_host_pins()==1;}
#else
#include "transport_pins.h"
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0,uintptr_t g=0){return ((uintptr_t(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t))f)(a,b,c,d,e,g);}
static bool pins(){
 if(__atomic_load_n(&checked,__ATOMIC_ACQUIRE))return true;
 unsigned char b[64];
 for(const auto &p:tether_transport_pins97)for(size_t i=0;i<p.size;i+=sizeof b){
  size_t n=p.size-i;if(n>sizeof b)n=sizeof b;
  if(iq4_native_self_read_01(nullptr,p.va+i,b,n)!=1||memcmp(b,p.bytes+i,n))return false;
 }
 __atomic_store_n(&checked,1u,__ATOMIC_RELEASE);return true;
}
#endif
static bool read(uintptr_t p,void *out,size_t n){return p>=4096&&p<=UINTPTR_MAX-n&&iq4_native_self_read_01(nullptr,p,out,n)==1;}
static uintptr_t word(uintptr_t p){uintptr_t v=0;return read(p,&v,sizeof v)?v:UINTPTR_MAX;}
static uint32_t number(uintptr_t p){uint32_t v=0;return read(p,&v,sizeof v)?v:UINT32_MAX;}
static bool idle(uintptr_t h){
 return number(h+0x8f4)==0&&word(h+0x968)==0&&number(h+0x95c)==0&&
        word(h+0x738)==0x9f18e0&&call(0x41497c,h+0x738)==0;
}
static bool basename(const char *name,size_t &n){
 if(!name)return false;
 for(n=0;n<=64&&name[n];++n){
  const unsigned char c=(unsigned char)name[n];
  if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='_'||c=='-'||c=='.'))return false;
 }
 if(n<5||n>64)return false;
 const char *s=name+n-4;
 return s[0]=='.'&&(s[1]=='J'||s[1]=='j')&&(s[2]=='P'||s[2]=='p')&&(s[3]=='G'||s[3]=='g');
}
static void stop(Transfer *t){retained=t;__atomic_store_n(&state,2u,__ATOMIC_RELEASE);}
static void release(Transfer *t){free(t);__atomic_store_n(&state,0u,__ATOMIC_RELEASE);}
}
extern "C" unsigned iq4_tether_transport_state_97(){return __atomic_load_n(&state,__ATOMIC_ACQUIRE);}
extern "C" int iq4_tether_send_jpeg_97(uintptr_t fs,const char *name,const void *jpeg,uint32_t bytes){
 size_t n=0;
 if(!jpeg||bytes<4||(uintptr_t)jpeg>UINTPTR_MAX-bytes||!basename(name,n)||fs<0x6c0+4096||!pins()||word(fs)!=0xda3988||word(fs-0x6c0)!=0xda37c0)return 0;
 const auto *source=(const unsigned char*)jpeg;
 if(source[0]!=0xff||source[1]!=0xd8||source[bytes-2]!=0xff||source[bytes-1]!=0xd9)return 0;
 unsigned expected=0;
 if(!__atomic_compare_exchange_n(&state,&expected,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
 auto *t=(Transfer*)calloc(1,sizeof(Transfer));
 if(!t){__atomic_store_n(&state,0u,__ATOMIC_RELEASE);return 0;}
 memcpy(t->name,name,n+1);
 const uintptr_t h=fs-0x6c0;
 bool borrow_uncertain=false,opened=false,success=false;
 try{
  call(0x825770,(uintptr_t)&t->file);
  opened=call(0x860358,fs,(uintptr_t)&t->file,(uintptr_t)t->name,1,1,0)==1;
  if(opened){
   uint32_t offset=0;
   while(offset<bytes){
    const uint32_t count=bytes-offset<chunk_size?bytes-offset:chunk_size;
    memcpy(t->chunk,source+offset,count);
    // Native may pass this pointer to another thread before throwing/failing.
    borrow_uncertain=true;
    if(call(0x8258b8,(uintptr_t)&t->file,(uintptr_t)t->chunk,count)!=count)break;
    borrow_uncertain=false;offset+=count;
   }
   if(offset==bytes)success=call(0x82580c,(uintptr_t)&t->file)==1;
  }
 }catch(...){success=false;}
 if(success){release(t);return 1;}
 // Do not run File::~File: its implicit Close would send End for a partial JPEG.
 // Abort instead, retaining our context if any zero-copy completion is unknown.
 try{if(t->file.open){call(0x8611a4,fs,(uintptr_t)&t->file);t->file.open=0;}}
 catch(...){borrow_uncertain=true;}
 bool safe=false;
 try{
  uintptr_t native_name=0;
  safe=!borrow_uncertain&&(idle(h)||(!opened&&read(h+0x8e8,&native_name,sizeof native_name)&&
                                    native_name!=(uintptr_t)t->name));
 }
 catch(...){safe=false;}
 if(safe)release(t);else stop(t);
 return 0;
}
