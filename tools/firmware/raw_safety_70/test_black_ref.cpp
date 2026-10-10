// Runs the currently linked receipt implementation, using its frozen host ports.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreturn-type"
#define main receipt_original_regression_main
#include "../jpeg_only_retire_75/test_receipt.cpp"
#undef main
#pragma clang diagnostic pop
int main() {
 unsigned cases=0,ordinary=0,excluded=0;
 for(unsigned prod=0;prod<2;++prod)for(unsigned first=0;first<2;++first)
 for(unsigned meta_first=0;meta_first<2;++meta_first)for(unsigned abort=0;abort<2;++abort)
 for(unsigned compare=0;compare<2;++compare)for(unsigned black=0;black<8;++black)
 for(unsigned format=0;format<3;++format) {
  init();requested.format=format;requested.size=0;
  put(production,0x1a0,uint8_t(prod));put(production,0x1488,uint32_t(compare));
  put(cm,0x2708,uint8_t(first));put(payload,0x490,uint8_t(meta_first));
  put(cm,0xc08,uint8_t(abort));put(cm,0x26fc,uint32_t(black));put(payload,0x484,uint32_t(black));
  const bool allowed=!prod&&!first&&!meta_first&&!abort&&!compare&&black<=4;
  const auto orig_cm=cm,orig_raw=raw,orig_meta=meta,orig_payload=payload,orig_prod=production;
  const unsigned q=enqueues, rm=removes;
  capture(2);
  assert(enqueues==q+1); // Factory enqueue always executes exactly once.
  assert(cm==orig_cm&&raw==orig_raw&&meta==orig_meta&&payload==orig_payload&&production==orig_prod);
  assert(removes==rm);
  assert(de_submits==(allowed?1u:0u)&&de_policies==(allowed?1u:0u));
  assert(iq4_new_raw_active_55()==((allowed&&format)?1u:0u));
  if(!allowed) {
   assert(!policyCalls&&!de_submits&&de_invalidations==1);
   Iq4NewRawTicket55 t{};
   assert(!iq4_new_raw_acquire_55(uintptr_t(node.data()),3,&requested,2,2,&t)&&!t.serial);
   const auto backup=backupEnqueues;
   iq4_new_raw_backup_enqueue_55((void*)0xabc000,3);
   assert(backupEnqueues==backup+1); // Black/ref unknown cannot suppress backup.
   ++excluded;
  }else ++ordinary;
  cleanup();++cases;
 }
 // RAW mode: native writer still receives complete sample data unchanged.
 init();requested.format=0;requested.size=0;capture(2);assert(store(2));
 int fd=open(currentPath.c_str(),O_RDONLY);assert(fd>=0);char bytes[1024];assert(read(fd,bytes,sizeof bytes)==sizeof bytes&&!close(fd));
 assert(!memcmp(bytes,"IIQfull",7));for(unsigned i=7;i<sizeof bytes;++i)assert(bytes[i]==0);
 assert(!iq4_new_raw_active_55()&&!removes); // No RAW-only retirement owner.
 cleanup();
 printf("PASS %u classification cases; %u ordinary, %u excluded; original enqueue once, caller memory unchanged, native backup retained, RAW-only file preserved. Native sensor/catalog/IO are explicit fixtures.\n",cases,ordinary,excluded);
}
