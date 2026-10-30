/* One IQP Worker is admitted at a time. Its request is stack-scoped; a card
 * producer may copy outside this short lock, then must recheck the epoch.
 * There is no idle cache, timestamp expiry, filename match or wait for a card. */
namespace {
struct Share146 {
 uint64_t epoch;uintptr_t node;Iq4NewRawPolicy55 policy;Iq4NewRawSnapshot114 snapshot;
 Iq4TetherJpeg97 jpeg;unsigned success;
};
static Share146 share146;
static uint64_t share_serial146;
static uint32_t share_lock146;
static void share_enter146(){while(__atomic_exchange_n(&share_lock146,1u,__ATOMIC_ACQUIRE)){
#if defined(__aarch64__)
 __asm__ volatile("yield" ::: "memory");
#endif
}}
static void share_leave146(){__atomic_store_n(&share_lock146,0u,__ATOMIC_RELEASE);}
static bool share_policy146(const Iq4NewRawPolicy55&p){
 return (p.format==1||p.format==2)&&(p.size==0||p.size==2)&&p.sd_mode<=5&&
  p.crop<=8&&p.generation;
}
static bool share_render_policy146(const Iq4NewRawPolicy55&a,const Iq4NewRawPolicy55&b){
 /* Admission has not resolved physical card routes. Receipt acquisition and
  * retries may change these masks, but they describe neither the pixels nor
  * an IQP ACK. Keep all remaining frozen policy fields exact. */
 auto left=a,right=b;left.jpeg_mask=left.raw_mask=right.jpeg_mask=right.raw_mask=0;
 return !memcmp(&left,&right,sizeof left);
}
static bool share_matches146(uintptr_t node,const Iq4NewRawPolicy55&p,const Iq4NewRawSnapshot114&s){
 return s.status_id&&share146.epoch&&share146.node==node&&share146.snapshot.status_id==s.status_id&&
  share146.snapshot.capture_seconds==s.capture_seconds&&share_render_policy146(share146.policy,p)&&
  !memcmp(&share146.snapshot.perspective,&s.perspective,sizeof s.perspective);
}
struct SharedRequest146 {
 uint64_t epoch=0;
 explicit SharedRequest146(const Shot&s){
  if(!s.node||!s.status_id||!share_policy146(s.policy))return;
  share_enter146();
  if(!share146.epoch&&share_serial146!=UINT64_MAX){epoch=++share_serial146;
   share146={};share146.epoch=epoch;share146.node=s.node;share146.policy=s.policy;
   share146.snapshot={s.perspective,s.seconds,s.status_id};
  }
  share_leave146();
 }
 bool take(Iq4TetherJpeg97*out,unsigned*success){
  bool found=false;if(!epoch||!out||out->data||!success)return false;
  share_enter146();if(share146.epoch==epoch&&share146.jpeg.data){
   *out=share146.jpeg;*success=share146.success;share146.jpeg={};found=true;
   /* Retire request immediately: no second producer can queue another copy. */
   share146={};
  }share_leave146();return found;
 }
 ~SharedRequest146(){Iq4TetherJpeg97 pending{};
  share_enter146();if(epoch&&share146.epoch==epoch){pending=share146.jpeg;share146={};}share_leave146();
  iq4_tether_jpeg_free_97(&pending);
 }
 SharedRequest146(const SharedRequest146&)=delete;SharedRequest146&operator=(const SharedRequest146&)=delete;
};
}
extern "C" void iq4_tether_jpeg_offer_146(uintptr_t node,const Iq4NewRawPolicy55*p,
 const Iq4NewRawSnapshot114*s,const uint8_t*bytes,uint32_t count,uint32_t w,uint32_t h,unsigned success){
 if(!node||!p||!s||!share_policy146(*p)||
    (success!=PC91_SAVED&&success!=PC92_LEVEL_SAVED&&success!=PC104_UNCORRECTED_SAVED))return;
 uint64_t epoch=0;share_enter146();
 if(share_matches146(node,*p,*s)&&!share146.jpeg.data)epoch=share146.epoch;
 share_leave146();if(!epoch)return;
 Iq4TetherJpeg97 copy{};
 if(!iq4_tether_jpeg_copy_146(bytes,count,w,h,&copy))return;
 share_enter146();if(share146.epoch==epoch&&share_matches146(node,*p,*s)&&!share146.jpeg.data){
  share146.jpeg=copy;share146.success=success;copy={};
 }share_leave146();iq4_tether_jpeg_free_97(&copy);
}
