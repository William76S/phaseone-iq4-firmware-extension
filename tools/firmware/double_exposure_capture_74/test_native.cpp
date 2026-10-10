#define IQ4_DE_NATIVE_TEST74
#include "native.cpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <array>
#include <algorithm>
struct Region {uintptr_t p;size_t n;};
static std::vector<Region> regions;
alignas(16) static unsigned char stack74[0x660],node74[0x200],preview74[0xa0],meta74[0x60],payload74[0x2500],worker74[16],cat74[0x800],table74[16],map74[160],observer74[8],vt74[0x50];
alignas(16) static unsigned char rgb74[921600];
static unsigned previewCalls,readyCalls,groups;static bool brokenPins,throws;
template<class T>void put(void*base,size_t off,T v){std::memcpy((char*)base+off,&v,sizeof v);}
template<size_t N>uintptr_t addr(unsigned char(&a)[N]){return uintptr_t(a);}
extern "C" int iq4_de_capture_read_74(uintptr_t p,void*out,size_t n){
 for(const auto&pin:DeNativePins74)if(p>=pin.va&&p+n<=pin.va+pin.bytes){std::memcpy(out,pin.data+p-pin.va,n);if(brokenPins)((char*)out)[0]^=1;return 1;}
 for(const auto&r:regions)if(p>=r.p&&n<=r.n&&p-r.p<=r.n-n){std::memcpy(out,(void*)p,n);return 1;}return 0;
}
extern "C" void iq4_de_preview_rgb_native_74(uintptr_t n,const void*p,uint32_t w,uint32_t h,uint32_t stride){
 assert(n==addr(node74)&&p==rgb74&&w==640&&h==480&&stride==1920);previewCalls++;
 assert(std::all_of(rgb74,rgb74+sizeof rgb74,[](unsigned char b){return b==0x51;}));if(throws)throw 74;
}
extern "C" void iq4_de_capture_ready_native_74(uintptr_t n,uint32_t index){assert(n==addr(node74)&&index==3);readyCalls++;if(throws)throw 74;}
static Iq4DeCall74 init(bool ui=false){
 regions.clear();for(const auto&r:std::array<Region,12>{{{addr(stack74),sizeof stack74},{addr(node74),sizeof node74},{addr(preview74),sizeof preview74},{addr(meta74),sizeof meta74},{addr(payload74),sizeof payload74},{addr(worker74),sizeof worker74},{addr(cat74),sizeof cat74},{addr(table74),sizeof table74},{addr(map74),sizeof map74},{addr(observer74),sizeof observer74},{addr(vt74),sizeof vt74},{addr(rgb74),sizeof rgb74}}}){regions.push_back(r);std::memset((void*)r.p,0,r.n);}
 std::memset(rgb74,0x51,sizeof rgb74);previewCalls=readyCalls=0;brokenPins=throws=false;
 put(node74,0x90,addr(meta74));put(meta74,0x40,addr(payload74));put(payload74,0x4b4,uint32_t(2));
 put(node74,0xa0,addr(preview74));put(preview74,0,uintptr_t(0xdb5668));put(preview74,0x48,uintptr_t(0xdb56a0));put(preview74,0x10,addr(node74));put(preview74,0x18,uint32_t(1));
 put(preview74,0x38,uint32_t(921600));put(preview74,0x40,addr(rgb74));Image im={0,640,480,1920,addr(rgb74)};put(preview74,0x20,im);
 put(stack74,0x5f0,addr(node74));put(stack74,0x530,addr(node74));put(stack74,0x538,addr(preview74));put(stack74,0x5e8,addr(payload74));put(stack74,0x118,addr(worker74));
 Iq4DeCall74 c={{addr(worker74),0x100000,addr(rgb74),640,480,2560,0,0,0},addr(stack74),addr(stack74)+16,0x7b9018};
 if(ui){put(stack74,0x58,addr(node74));put(stack74,0x74,uint32_t(3));put(stack74,0x28,addr(cat74));put(node74,0x24,uint8_t(1));put(node74,0xd8,uint32_t(3));
  put(cat74,0,uintptr_t(0xb7ece0));put(cat74,0x778,addr(observer74));put(observer74,0,addr(vt74));put(vt74,0x48,uintptr_t(0x492000));
  put(cat74,0x1a8,uint32_t(4));put(cat74,0x1b8,uint32_t(4));put(cat74,0x1b0,addr(table74));put(table74,0,addr(map74));put(table74,8,addr(map74)+sizeof map74);put(map74,3*40+0x20,addr(node74));
  c.args[0]=addr(observer74);c.args[1]=addr(node74);c.args[2]=0x492000;c.return_pc=0x49299c;c.caller_fp=c.caller_sp;
 }
 return c;
}
int main(){
 auto c=init();iq4_de_preview_after_native_74(&c);assert(previewCalls==1);groups++;
 for(unsigned k=0;k<15;++k){c=init();switch(k){
  case 0:c.return_pc++;break;case 1:c.caller_fp-=16;break;case 2:brokenPins=true;break;
  case 3:put(payload74,0x4b4,uint32_t(0));break;case 4:put(payload74,0x4b4,uint32_t(1));break;
  case 5:put(preview74,0x38,uint32_t(921599));break;case 6:put(preview74,0x40,addr(rgb74)+8);break;
  case 7:put(preview74,0x18,uint32_t(0));break;case 8:put(preview74,0x10,addr(node74)+8);break;
  case 9:put(payload74,0x18,uint32_t(90));break;case 10:put(payload74,0x490,uint8_t(1));break;
  case 11:put(preview74,0x24,uint32_t(4));break;case 12:c.args[2]++;break;
  case 13:put(stack74,0x538,addr(preview74)+8);break;case 14:put(node74,0xa0,addr(preview74)+8);break;
 }iq4_de_preview_after_native_74(&c);assert(!previewCalls);groups++;}
 c=init();throws=true;iq4_de_preview_after_native_74(&c);assert(previewCalls==1);groups++;
 c=init(true);iq4_de_ready_after_native_74(&c);assert(readyCalls==1);groups++;
 for(unsigned k=0;k<9;++k){c=init(true);switch(k){
  case 0:c.return_pc++;break;case 1:c.args[2]++;break;case 2:put(node74,0xd8,uint32_t(2));break;
  case 3:put(map74,3*40+0x20,addr(node74)+8);break;case 4:put(cat74,0x1b8,uint32_t(3));break;
  case 5:put(table74,8,addr(map74)+159);break;case 6:put(node74,0x24,uint8_t(0));break;
  case 7:put(payload74,0x484,uint32_t(6));break;case 8:put(cat74,0x778,addr(observer74)+8);break;
 }iq4_de_ready_after_native_74(&c);assert(!readyCalls);groups++;}
 c=init(true);throws=true;iq4_de_ready_after_native_74(&c);assert(readyCalls==1);groups++;
 iq4_de_preview_after_native_74(nullptr);iq4_de_ready_after_native_74(nullptr);groups++;
 std::printf("PASS %u exact-frame, cache-owner, capacity, identity and rejection groups; native memory/read/callback are explicit fixtures\n",groups);
}
