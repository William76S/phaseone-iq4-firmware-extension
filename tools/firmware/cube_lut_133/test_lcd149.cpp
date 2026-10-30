#define IQ4_LUT_CACHE_HOST149 1
#include "core.cpp"
#include <cassert>
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <string>
#include <vector>
#include <cstdio>
static std::atomic<unsigned> allocations149{0},frees149{0};
static bool fail149=false,block149=false,entered149=false,permit149=false;
static std::mutex mutex149;static std::condition_variable cv149;
extern "C" void*iq4_lut_cache_alloc_149(size_t n){
 ++allocations149;std::unique_lock<std::mutex> lock(mutex149);
 if(block149){entered149=true;cv149.notify_all();cv149.wait(lock,[]{return permit149;});}
 return fail149?nullptr:malloc(n);
}
extern "C" void iq4_lut_cache_free_149(void*p){assert(p);++frees149;free(p);}
static std::string cube149(unsigned n){std::string s="LUT_3D_SIZE "+std::to_string(n)+"\nDOMAIN_MIN -0.1 0 0.05\nDOMAIN_MAX 1.1 0.9 1\n";char line[120];
 for(unsigned b=0;b<n;++b)for(unsigned g=0;g<n;++g)for(unsigned r=0;r<n;++r){
  snprintf(line,sizeof line,"%.9g %.9g %.9g\n",1.1-(double)r/(n-1),((g*17+b*3)%(n+1))/(double)n,(r+2*g+3*b)/(double)(6*n)-.05);s+=line;
 }return s;}
static uint64_t install149(unsigned n,unsigned mode=3){auto text=cube149(n);unsigned error=99;auto*m=iq4_cube_parse_133(text.data(),text.size(),&error);assert(m&&!error);uint64_t k=iq4_lut_reserve_139(m);assert(k&&iq4_lut_commit_139(k,mode,100)&&iq4_lut_retain_133(k));return k|100u;}
static void compare149(uint64_t key,unsigned palette){
 const int x=13,y=21,w=401,h=211;std::vector<uint8_t> screen(800*480*4,0xa7),before,src(w*h*3),expected(src.size());
 for(int j=0;j<h;++j)for(int i=0;i<w;++i){unsigned t=(j*w+i)%palette;uint8_t*p=&screen[4*((y+j)*800+x+i)];p[0]=(uint8_t)(i*29+j*7);p[1]=(uint8_t)(t*31);p[2]=(uint8_t)(t*47);p[3]=(uint8_t)(t*119);memcpy(&src[3*(j*w+i)],p+1,3);}
 before=screen;assert(iq4_lut_rgb_133(key,src.data(),expected.data(),w,h,nullptr));unsigned count=allocations149;
 assert(iq4_lut_lcd_133(key,screen.data(),x,y,w,h)&&allocations149==count);
 for(int j=0;j<480;++j)for(int i=0;i<800;++i){size_t at=4*(j*800+i);
  if(i>=x&&i<x+w&&j>=y&&j<y+h){assert(screen[at]==before[at]);assert(!memcmp(&screen[at+1],&expected[3*((j-y)*w+i-x)],3));}
  else assert(!memcmp(&screen[at],&before[at],4));
 }
}
int main(){
 auto key=install149(33,2);assert(!lcd_bytes149);compare149(key,37); // JPEG-only creates no LV workspace.
 assert(iq4_lut_settings_139(3,100)&&lcd_bytes149==cache_bytes149(*held_model(key)));
 for(unsigned pct:{0u,1u,25u,50u,75u,99u,100u})for(unsigned palette:{1u,37u,256u,845u}){compare149((key&~UINT64_C(255))|pct,palette);compare149((key&~UINT64_C(255))|pct,palette);}
 iq4_lut_release_133(key);
 // Two largest caches fit the shared budget; a third uses exact fallback.
 auto one=install149(65),two=install149(65),three=install149(65);
 assert(held_model(one)->lcd_r149&&held_model(two)->lcd_r149&&!held_model(three)->lcd_r149&&lcd_bytes149<=LcdBudget149);
 compare149(one,37);compare149(three,37);iq4_lut_release_133(one);
 assert(iq4_lut_settings_139(3,100)&&held_model(three)->lcd_r149&&lcd_bytes149<=LcdBudget149);
 iq4_lut_release_133(two);iq4_lut_release_133(three);
 // Failed preparation does not disable either JPEG or LV grading.
 fail149=true;key=install149(17);assert(!held_model(key)->lcd_r149);compare149(key,37);fail149=false;
 // During background preparation, draws use the immutable original table.
 block149=true;entered149=permit149=false;unsigned count=allocations149;
 std::thread prepare([]{assert(iq4_lut_settings_139(3,100));});
 {std::unique_lock<std::mutex> lock(mutex149);cv149.wait(lock,[]{return entered149;});}
 assert(iq4_lut_settings_139(3,100));compare149(key,37);
 {std::lock_guard<std::mutex> lock(mutex149);permit149=true;cv149.notify_all();}
 prepare.join();block149=false;assert(allocations149==count+1&&held_model(key)->lcd_r149);compare149(key,37);
 // Cache publication and reads of one model can race with selection changes.
 std::atomic<bool> stop{false};std::thread render([&]{while(!stop.load()){compare149(key,37);}});
 for(unsigned i=0;i<15;++i){auto next=install149(2);iq4_lut_release_133(next);}stop=true;render.join();iq4_lut_release_133(key);
 auto off=install149(2,0);iq4_lut_release_133(off);assert(!lcd_bytes149);
 puts("PASS LUT LV cache: exact JPEG reference, alpha/clip/padding, strength-tagged memo, bounded65-grid budget, OOM fallback, no draw allocation, concurrent preparation/publication and generation lifetime");
}
