#include "lut.h"
#include <stdlib.h>
#include <string.h>

struct Iq4Cube133 {
 unsigned n;char title[65];float lo[3],hi[3];
 struct Axis {unsigned index;float t;} axis[3][256];
 float *table;
 /* Optional immutable LV-only R-axis interpolation cache; not serialized. */
 float *lcd_r149; unsigned lcd_building149;
};
namespace {
struct Span{const char*p;size_t n;};
static bool space(char c){return c==' '||c=='\t'||c=='\r';}
static Span trim(Span s){while(s.n&&space(*s.p)){++s.p;--s.n;}while(s.n&&space(s.p[s.n-1]))--s.n;return s;}
static Span token(Span&s){s=trim(s);size_t n=0;while(n<s.n&&!space(s.p[n]))++n;Span r={s.p,n};s.p+=n;s.n-=n;return r;}
static bool is(Span s,const char*p){return s.n==strlen(p)&&!memcmp(s.p,p,s.n);}
static bool number(Span s,float*out){
 if(!s.n||s.n>64)return false;size_t i=0;int sign=1,exp=0,es=1,frac=0,digits=0;double value=0;
 if(s.p[i]=='+'||s.p[i]=='-'){if(s.p[i++]=='-')sign=-1;}
 while(i<s.n&&s.p[i]>='0'&&s.p[i]<='9'){value=value*10+s.p[i++]-'0';++digits;}
 if(i<s.n&&s.p[i]=='.'){++i;while(i<s.n&&s.p[i]>='0'&&s.p[i]<='9'){value=value*10+s.p[i++]-'0';++digits;++frac;}}
 if(!digits)return false;
 const size_t mantissa_end=i;
 if(i<s.n&&(s.p[i]=='e'||s.p[i]=='E')){
  ++i;if(i<s.n&&(s.p[i]=='+'||s.p[i]=='-')){if(s.p[i++]=='-')es=-1;}
  size_t begin=i;while(i<s.n&&s.p[i]>='0'&&s.p[i]<='9'){exp=exp*10+s.p[i++]-'0';if(exp>100)return false;}
  if(i==begin)return false;
 }
 if(i!=s.n)return false;exp=es*exp-frac;
 // Only a seven-place decimal can equal the inclusive limit. Check its
 // significant digits before rounding to double or float.
 if(value!=0&&digits+exp>=7){
  int significant=0;bool exactly_one=true;
  for(size_t k=0;k<mantissa_end;++k){
   const char c=s.p[k];if(c<'0'||c>'9'||(!significant&&c=='0'))continue;
   if(c!=(significant?'0':'1'))exactly_one=false;
   ++significant;
  }
  if(significant+exp>7)return false;
  if(significant+exp==7){
   if(!exactly_one)return false;
   *out=sign*1000000.f;return true;
  }
 }
 while(exp>0){value*=10;--exp;}while(exp<0){value*=.1;++exp;}
 value*=sign;if(!__builtin_isfinite(value))return false;
 *out=(float)value;return __builtin_isfinite(*out);
}
static bool triple(Span s,float*out){for(unsigned i=0;i<3;++i)if(!number(token(s),out+i))return false;return !trim(s).n;}
static bool title(Span s,char*out){
 s=trim(s);if(s.n<2||s.p[0]!='"'||s.p[s.n-1]!='"')return false;
 char raw[256];unsigned used=0;for(size_t i=1;i+1<s.n;++i){unsigned char c=s.p[i];
  if(c=='\\'){if(++i+1>=s.n)return false;c=s.p[i];if(c!='\\'&&c!='"')return false;}
  else if(c=='"')return false;
  if(c<32||c==127||used>=sizeof raw)return false;raw[used++]=(char)c;
 }
 unsigned kept=0;
 for(unsigned i=0;i<used;){unsigned char c=raw[i];unsigned n=c<128?1:c>=194&&c<=223?2:c>=224&&c<=239?3:c>=240&&c<=244?4:0;
  if(!n||i+n>used)return false;unsigned value=c&((1u<<(7-n))-1u);
  for(unsigned j=1;j<n;++j){unsigned char next=raw[i+j];if((next&192)!=128)return false;value=(value<<6)|(next&63);}
  if((n==3&&(value<2048||(value>=0xd800&&value<=0xdfff)))||(n==4&&(value<65536||value>0x10ffff)))return false;
  i+=n;if(i<=64)kept=i;
 }
 memcpy(out,raw,kept);out[kept]=0;return true;
}
struct Slot{Iq4Cube133*model;uint64_t generation;unsigned refs;};
static Slot slots[8];static uint64_t serial,selected;static unsigned lock,mode,strength=100;
static void enter(){unsigned v;do{v=0;}while(!__atomic_compare_exchange_n(&lock,&v,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED));}
static void leave(){__atomic_store_n(&lock,0u,__ATOMIC_RELEASE);}
static Slot*find(uint64_t key){unsigned index=(unsigned)((key>>8)&255);if(!index||index>8)return nullptr;
 Slot*s=slots+index-1;return s->model&&s->generation==(key>>16)&&((key&255)<=100)?s:nullptr;}
static Iq4Cube133*drop(uint64_t key){Slot*s=find(key);if(!s||!s->refs)return nullptr;
 if(--s->refs)return nullptr;auto*m=s->model;s->model=nullptr;return m;}
static uint64_t acquire(unsigned bit){
 enter();uint64_t key=0;if((mode&bit)&&strength){auto*s=find(selected);if(s&&s->refs<1000000){++s->refs;key=(selected&~UINT64_C(255))|strength;}}leave();return key;
}
/* Three independent RGB lanes, same float operation order and final 8-bit
 * quantization as the scalar reference. No approximate LUT, larger persistent
 * table, fast-math, FMA contraction or cross-pixel state. AArch64 lowers this
 * vector arithmetic to its baseline SIMD instructions. Load exactly 3 floats. */
typedef float RgbVector146 __attribute__((vector_size(16)));
static RgbVector146 rgb146(const float*p){return RgbVector146{p[0],p[1],p[2],0.f};}
static RgbVector146 lerp146(RgbVector146 a,RgbVector146 b,float t){return a*(1-t)+b*t;}
static void pixel(const Iq4Cube133&m,unsigned percent,const uint8_t*src,uint8_t*dst){
 const auto a=m.axis[0][src[0]],b=m.axis[1][src[1]],c=m.axis[2][src[2]];
 const size_t i=3u*(a.index+m.n*(b.index+m.n*c.index)),y=3u*m.n,z=y*m.n;
 const float*t=m.table+i;const float k=percent*.01f;
 RgbVector146 v=lerp146(lerp146(lerp146(rgb146(t),rgb146(t+3),a.t),
                              lerp146(rgb146(t+y),rgb146(t+y+3),a.t),b.t),
                       lerp146(lerp146(rgb146(t+z),rgb146(t+z+3),a.t),
                              lerp146(rgb146(t+y+z),rgb146(t+y+z+3),a.t),b.t),c.t);
 const RgbVector146 original={(float)src[0],(float)src[1],(float)src[2],0.f};
 v=lerp146(original/255.f,v,k)*255.f;
 for(unsigned ch=0;ch<3;++ch)dst[ch]=(uint8_t)(v[ch]<=0?0:v[ch]>=255?255:v[ch]+.5f);
}
/* JPEG has no alpha byte or preview memo. Each R interpolation reads
 * two adjacent RGB triplets. axes() caps the lower index at n-2, so
 * exactly 16 + 8 bytes are available even at the upper corner. */
#if defined(__clang__) && !defined(IQ4_LUT_REFERENCE157)
#if __has_builtin(__builtin_elementwise_min) && __has_builtin(__builtin_elementwise_max) && \
    __has_builtin(__builtin_convertvector) && __has_builtin(__builtin_shufflevector)
#define IQ4_LUT_VECTOR157 1
using RgbUnsigned157 = unsigned __attribute__((vector_size(16)));
static inline RgbVector146 rgb_pair157(const float*p,float t){
 RgbVector146 head,tail={};
 __builtin_memcpy(&head,p,16);
 __builtin_memcpy(&tail,p+4,8);
 return lerp146(head,__builtin_shufflevector(head,tail,3,4,5,6),t);
}
template<bool Full>
static int jpeg_pixels157(const Iq4Cube133&m,float mix,const uint8_t*src,uint8_t*dst,
                          uint32_t w,uint32_t h,int(*guard)(void)){
 const size_t row=3u*m.n,plane=row*m.n;
 const RgbVector146 black={},white={255.f,255.f,255.f,255.f};
 for(uint32_t y=0;y<h;++y){
  if(guard&&!(y%32)&&!guard())return 0;
  for(uint32_t x=0;x<w;++x,src+=3,dst+=3){
   const auto a=m.axis[0][src[0]],b=m.axis[1][src[1]],c=m.axis[2][src[2]];
   const float*t=m.table+3u*a.index+row*b.index+plane*c.index;
   const auto low=lerp146(rgb_pair157(t,a.t),rgb_pair157(t+row,a.t),b.t);
   const auto high=lerp146(rgb_pair157(t+plane,a.t),rgb_pair157(t+plane+row,a.t),b.t);
   auto value=lerp146(low,high,c.t);
   if constexpr(!Full){
    const RgbVector146 original={(float)src[0],(float)src[1],(float)src[2],0.f};
    value=lerp146(original/255.f,value,mix);
   }
   const auto clipped=__builtin_elementwise_min(white,__builtin_elementwise_max(value*255.f,black));
   const auto channels=__builtin_convertvector(clipped+.5f,RgbUnsigned157);
   for(unsigned ch=0;ch<3;++ch)dst[ch]=(uint8_t)channels[ch];
  }
 }
 return !guard||guard();
}
#endif
#endif
/* Precompute exactly the first (R) interpolation, leaving the original G/B
 * order and final quantization intact. No coarser sampling or frame skipping.
 * One 65-point cache plus memo is 13,011,968 bytes; all live models
 * share a 26 MiB ceiling. */
static unsigned lcd_bytes149;
static constexpr unsigned LcdBudget149=26u*1024u*1024u;
/* 4096 exact-color memo entries are local to this immutable model. Each atomic
 * word stores input RGB + strength with its output, never a lossy color key.
 * Low-hit noisy images bypass memoization after two rows; large 65-point maps
 * then use the compact original table rather than random reads of a 13 MiB cache. */
#ifdef IQ4_LUT_CACHE_HOST149
extern "C" void*iq4_lut_cache_alloc_149(size_t);
extern "C" void iq4_lut_cache_free_149(void*);
static void*cache_alloc149(size_t n){return iq4_lut_cache_alloc_149(n);}
static void cache_free149(void*p){iq4_lut_cache_free_149(p);}
#else
static void*cache_alloc149(size_t n){return malloc(n);}
static void cache_free149(void*p){free(p);}
#endif
static unsigned cache_bytes149(const Iq4Cube133&m){return m.n*m.n*256u*3u*sizeof(float)+4096u*sizeof(uint64_t);}
static void prepare_lcd149(Iq4Cube133*m){
 if(__atomic_load_n(&m->lcd_r149,__ATOMIC_ACQUIRE))return;
 unsigned zero=0;if(!__atomic_compare_exchange_n(&m->lcd_building149,&zero,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return;
 if(__atomic_load_n(&m->lcd_r149,__ATOMIC_ACQUIRE)){__atomic_store_n(&m->lcd_building149,0u,__ATOMIC_RELEASE);return;}
 const unsigned bytes=cache_bytes149(*m);unsigned used=__atomic_load_n(&lcd_bytes149,__ATOMIC_ACQUIRE);bool reserved=false;
 while(used<=LcdBudget149-bytes){
  if(__atomic_compare_exchange_n(&lcd_bytes149,&used,used+bytes,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){reserved=true;break;}
 }
 float*cache=reserved?(float*)cache_alloc149(bytes):nullptr;
 if(cache){
  for(unsigned b=0;b<m->n;++b)for(unsigned g=0;g<m->n;++g)for(unsigned r=0;r<256;++r){
   const auto a=m->axis[0][r];const float*t=m->table+3u*(a.index+m->n*(g+m->n*b));
   const RgbVector146 v=lerp146(rgb146(t),rgb146(t+3),a.t);
   float*d=cache+3u*(r+256u*(g+m->n*b));for(unsigned ch=0;ch<3;++ch)d[ch]=v[ch];
  }
  memset((uint8_t*)cache+bytes-4096u*sizeof(uint64_t),0,4096u*sizeof(uint64_t));
  __atomic_store_n(&m->lcd_r149,cache,__ATOMIC_RELEASE);
 }else if(reserved)__atomic_sub_fetch(&lcd_bytes149,bytes,__ATOMIC_RELEASE);
 __atomic_store_n(&m->lcd_building149,0u,__ATOMIC_RELEASE);
}
static void lcd_pixel149(const Iq4Cube133&m,const float*cache,unsigned percent,const uint8_t*src,uint8_t*dst){
 const auto b=m.axis[1][src[1]],c=m.axis[2][src[2]];
 const size_t i=3u*(src[0]+256u*(b.index+m.n*c.index)),y=3u*256u,z=y*m.n;
 const float*t=cache+i;
 RgbVector146 v=lerp146(lerp146(rgb146(t),rgb146(t+y),b.t),
                      lerp146(rgb146(t+z),rgb146(t+y+z),b.t),c.t);
 const float mix=percent*.01f;
 if(mix==1.f)v=v*255.f;
 else{const RgbVector146 original={(float)src[0],(float)src[1],(float)src[2],0.f};v=lerp146(original/255.f,v,mix)*255.f;}
 for(unsigned ch=0;ch<3;++ch)dst[ch]=(uint8_t)(v[ch]<=0?0:v[ch]>=255?255:v[ch]+.5f);
}
static Iq4Cube133*held_model(uint64_t key){enter();auto*s=find(key);Iq4Cube133*m=s?s->model:nullptr;leave();return m;}
/* Import/settings/restore caller, never the LCD draw callback. A retained
 * generation survives concurrent selection changes during preparation. */
static void prepare_selected149(){
 const uint64_t key=acquire(IQ4_LUT_LV133);if(!key)return;
 auto*m=held_model(key);if(m)prepare_lcd149(m);iq4_lut_release_133(key);
}

static bool axes(Iq4Cube133*m){
 for(unsigned ch=0;ch<3;++ch){float span=m->hi[ch]-m->lo[ch];if(!(span>0)||!__builtin_isfinite(span))return false;
  for(unsigned x=0;x<256;++x){
   // A domain narrower than one input code may straddle x/255 between
   // adjacent float values. Normalize before rounding the fraction.
   float t;
   if(span<1.f/255.f){
    const double v=(x/255.0-m->lo[ch])/((double)m->hi[ch]-m->lo[ch]);
    t=v<=0?0.f:v>=1?1.f:(float)v;
   }else t=(x/255.f-m->lo[ch])/span;
   if(t<0)t=0;if(t>1)t=1;t*=m->n-1;
   unsigned i=(unsigned)t;if(i>=m->n-1)i=m->n-2;m->axis[ch][x]={i,t-i};}}
 return true;
}
static uint32_t get32(const uint8_t*p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void put32(uint8_t*p,uint32_t v){for(unsigned i=0;i<4;++i)p[i]=(uint8_t)(v>>(8*i));}
static uint32_t sum(const uint8_t*p,size_t n){uint32_t v=2166136261u;while(n--)v=(v^*p++)*16777619u;return v;}
static void put_float(uint8_t*p,float v){uint32_t u;static_assert(sizeof v==sizeof u,"binary32");memcpy(&u,&v,4);put32(p,u);}
static float get_float(const uint8_t*p){uint32_t u=get32(p);float v;memcpy(&v,&u,4);return v;}
}
extern "C" void iq4_cube_free_133(Iq4Cube133*m){if(m){
 float*cache=__atomic_load_n(&m->lcd_r149,__ATOMIC_ACQUIRE);
 if(cache){cache_free149(cache);__atomic_sub_fetch(&lcd_bytes149,cache_bytes149(*m),__ATOMIC_RELEASE);}
 free(m->table);free(m);
}}
extern "C" Iq4Cube133*iq4_cube_parse_133(const char*bytes,size_t length,unsigned*error){
 if(error)*error=IQ4_LUT_PARSE133;
 if(!bytes||!length||length>16u*1024*1024)return nullptr;
 auto*m=(Iq4Cube133*)calloc(1,sizeof(Iq4Cube133));if(!m){if(error)*error=IQ4_LUT_MEMORY133;return nullptr;}
 m->hi[0]=m->hi[1]=m->hi[2]=1;memcpy(m->title,"LUT.cube",9);
 size_t at=length>=3&&!memcmp(bytes,"\xef\xbb\xbf",3)?3:0,count=0;unsigned seen=0;bool data=false,ok=true;
 while(at<length&&ok){
  while(at<length&&bytes[at]=='\n')++at;
  if(at==length)break;
  if(bytes[at]=='\r'&&at+1<length&&bytes[at+1]=='\n'){at+=2;continue;}
  const size_t limit=length-at>4097?4097:length-at;
  const char*nl=(const char*)memchr(bytes+at,'\n',limit);
  const size_t end=nl?(size_t)(nl-bytes):at+limit;
  Span line{bytes+at,end-at};at=end+(end<length);if(line.n>4096||memchr(line.p,0,line.n)){ok=false;break;}
  // Once the first triple has been accepted, only further numeric
  // triples and comments are legal. Quoted titles are header-only.
  if(data){
   if(const char*hash=(const char*)memchr(line.p,'#',line.n))line.n=(size_t)(hash-line.p);
   line=trim(line);if(!line.n)continue;
   ok=count<(size_t)m->n*m->n*m->n&&triple(line,m->table+3*count);
   if(ok)++count;
   continue;
  }
  bool quoted=false,escape=false;for(size_t i=0;i<line.n;++i){char ch=line.p[i];
   if(escape){escape=false;continue;}if(quoted&&ch=='\\'){escape=true;continue;}
   if(ch=='"')quoted=!quoted;else if(ch=='#'&&!quoted){line.n=i;break;}}
  line=trim(line);if(!line.n)continue;Span rest=line,key=token(rest);unsigned bit=0;
  if(is(key,"TITLE"))bit=1;else if(is(key,"LUT_3D_SIZE"))bit=2;else if(is(key,"DOMAIN_MIN"))bit=4;else if(is(key,"DOMAIN_MAX"))bit=8;else if(is(key,"LUT_3D_INPUT_RANGE"))bit=16;
  if(bit){if(data||(seen&bit)){ok=false;break;}seen|=bit;
   if((seen&16)&&(seen&12)){ok=false;break;}
   if(bit==1)ok=title(rest,m->title);
   else if(bit==2){Span n=token(rest);unsigned value=0;ok=n.n&&n.n<=2&&!trim(rest).n;
    for(size_t i=0;i<n.n&&ok;++i){ok=n.p[i]>='0'&&n.p[i]<='9';if(ok)value=value*10+n.p[i]-'0';}
    ok=ok&&value>=2&&value<=65;if(ok){m->n=value;m->table=(float*)malloc((size_t)value*value*value*3*sizeof(float));if(!m->table){ok=false;if(error)*error=IQ4_LUT_MEMORY133;}}
   }else if(bit==16){float lo=0,hi=0;ok=number(token(rest),&lo)&&number(token(rest),&hi)&&!trim(rest).n;
    for(unsigned ch=0;ch<3;++ch){m->lo[ch]=lo;m->hi[ch]=hi;}
   }else ok=triple(rest,bit==4?m->lo:m->hi);
  }else{data=true;ok=(seen&2)&&count<(size_t)m->n*m->n*m->n&&triple(line,m->table+3*count);if(ok)++count;}
 }
 ok=ok&&(seen&2)&&count==(size_t)m->n*m->n*m->n;
 if(ok)ok=axes(m);
 if(!ok){iq4_cube_free_133(m);return nullptr;}if(!m->title[0])memcpy(m->title,"LUT.cube",9);if(error)*error=0;return m;
}
extern "C" int iq4_lut_install_133(Iq4Cube133*m){
 const uint64_t key=iq4_lut_reserve_139(m);return key&&iq4_lut_commit_139(key,3,100);
}
extern "C" uint64_t iq4_lut_reserve_139(Iq4Cube133*m){
 if(!m||!m->table||m->n<2||m->n>65)return 0;enter();int index=-1;
 for(unsigned i=0;i<8;++i)if(!slots[i].model){index=(int)i;break;}
 if(index<0||serial==UINT64_C(0xffffffffffff)){leave();return 0;}
 auto&s=slots[index];s={m,++serial,1};uint64_t key=(s.generation<<16)|((uint64_t)(index+1)<<8);leave();return key;
}
extern "C" int iq4_lut_commit_139(uint64_t key,unsigned target_mode,unsigned target_strength){
 if(target_mode>3||target_strength>100)return 0;enter();auto*s=find(key);
 if(!s||!s->refs||key==selected){leave();return 0;}
 Iq4Cube133*old=drop(selected);selected=key;
 strength=target_strength;__atomic_store_n(&mode,target_mode,__ATOMIC_RELEASE);leave();iq4_cube_free_133(old);prepare_selected149();return 1;
}
extern "C" unsigned iq4_lut_mode_133(){return __atomic_load_n(&mode,__ATOMIC_ACQUIRE);}
extern "C" int iq4_lut_settings_139(unsigned n,unsigned percent){
 if(n>3||percent>100)return 0;enter();int ok=!n||find(selected);
 if(ok){strength=percent;__atomic_store_n(&mode,n,__ATOMIC_RELEASE);}leave();if(ok)prepare_selected149();return ok;
}
extern "C" unsigned iq4_lut_strength_133(){enter();unsigned n=strength;leave();return n;}
extern "C" int iq4_lut_set_mode_133(unsigned n){if(n>3)return 0;enter();int ok=!n||find(selected);if(ok)__atomic_store_n(&mode,n,__ATOMIC_RELEASE);leave();if(ok)prepare_selected149();return ok;}
extern "C" int iq4_lut_set_strength_133(unsigned n){if(n>100)return 0;enter();strength=n;leave();return 1;}
extern "C" void iq4_lut_title_133(char*out,size_t n){if(!out||!n)return;enter();auto*s=find(selected);const char*p=s?s->model->title:"";size_t size=strlen(p);if(size>=n)size=n-1;memcpy(out,p,size);out[size]=0;leave();}
extern "C" uint64_t iq4_lut_capture_133(){return acquire(2);}
extern "C" uint64_t iq4_lut_display_133(){return acquire(1);}
extern "C" int iq4_lut_retain_133(uint64_t key){if(!key)return 1;enter();auto*s=find(key);int ok=s&&s->refs<1000000;if(ok)++s->refs;leave();return ok;}
extern "C" void iq4_lut_release_133(uint64_t key){if(!key)return;enter();auto*m=drop(key);leave();iq4_cube_free_133(m);}
extern "C" int iq4_lut_rgb_133(uint64_t key,const uint8_t*src,uint8_t*dst,uint32_t w,uint32_t h,int(*guard)(void)){
 if(!src||!dst||!w||!h||w>5660||h>5660||(uint64_t)w*h>24026700u)return 0;
 if(!key){if(guard&&!guard())return 0;if(src!=dst)memcpy(dst,src,(size_t)w*h*3);return !guard||guard();}
 Iq4LutLease133 hold(key);if(hold.key!=key)return 0;auto*m=held_model(key);if(!m)return 0;
#ifdef IQ4_LUT_VECTOR157
 /* In directed rounding modes even 100 * .01f can be below 1. */
 const float mix=(unsigned)(key&255u)*.01f;
 return mix==1.f?jpeg_pixels157<true>(*m,mix,src,dst,w,h,guard):
                 jpeg_pixels157<false>(*m,mix,src,dst,w,h,guard);
#else
 for(uint32_t y=0;y<h;++y){if(guard&&!(y%32)&&!guard())return 0;
  for(uint32_t x=0;x<w;++x){size_t at=3u*((size_t)y*w+x);pixel(*m,(unsigned)(key&255),src+at,dst+at);}}
 return !guard||guard();
#endif
}
extern "C" int iq4_lut_lcd_133(uint64_t key,uint8_t*p,int32_t x,int32_t y,int32_t w,int32_t h){
 if(!key||!p||x<0||y<0||w<=0||h<=0||x>800-w||y>480-h)return 0;
 Iq4LutLease133 hold(key);if(hold.key!=key)return 0;auto*m=held_model(key);if(!m)return 0;
 const float*cache=__atomic_load_n(&m->lcd_r149,__ATOMIC_ACQUIRE);
 if(cache){
  auto*memo=(uint64_t*)(void*)(cache+(size_t)m->n*m->n*256u*3u);
  unsigned hits=0,attempts=0;bool enabled=true;const unsigned percent=(unsigned)(key&255);
  for(int32_t row=y;row<y+h;++row){
   if(!enabled){
    if(m->n>33){for(int32_t col=x;col<x+w;++col){uint8_t*rgb=p+4*(800*row+col)+1;pixel(*m,percent,rgb,rgb);}}
    else{for(int32_t col=x;col<x+w;++col){uint8_t*rgb=p+4*(800*row+col)+1;lcd_pixel149(*m,cache,percent,rgb,rgb);}}
    continue;
   }
   for(int32_t col=x;col<x+w;++col){uint8_t*argb=p+4*(800*row+col);uint32_t raw;memcpy(&raw,argb,4);
    {const uint32_t color=raw>>8,tag=color|((percent+1u)<<24);const unsigned index=(color*UINT32_C(2654435761))>>20;
     const uint64_t saved=__atomic_load_n(memo+index,__ATOMIC_RELAXED);++attempts;
     if((uint32_t)(saved>>32)==tag){const uint32_t result=((uint32_t)saved<<8)|(raw&255u);memcpy(argb,&result,4);++hits;continue;}
     lcd_pixel149(*m,cache,percent,argb+1,argb+1);uint32_t result;memcpy(&result,argb,4);
     __atomic_store_n(memo+index,((uint64_t)tag<<32)|(result>>8),__ATOMIC_RELAXED);
    }
   }
   if(row==y+1&&hits*2<attempts)enabled=false;
  }
 }
 else{for(int32_t row=y;row<y+h;++row)for(int32_t col=x;col<x+w;++col){uint8_t*rgb=p+4*(800*row+col)+1;pixel(*m,(unsigned)(key&255),rgb,rgb);}}
 return 1;
}
/* A checked binary cache avoids parsing megabytes of decimal text at boot.
 * No C++ pointers, padding, axis caches or native ABI are stored on disk. */
extern "C" void*iq4_cube_encode_139(const Iq4Cube133*m,size_t*out){
 if(!m||!out||!m->table||m->n<2||m->n>65)return nullptr;
 const size_t count=(size_t)m->n*m->n*m->n*3,bytes=116+count*4;
 auto*p=(uint8_t*)calloc(1,bytes);if(!p)return nullptr;
 memcpy(p,"IQ4LUTB1",8);put32(p+8,(uint32_t)bytes);put32(p+12,m->n);
 for(unsigned i=0;i<3;++i){put_float(p+16+4*i,m->lo[i]);put_float(p+28+4*i,m->hi[i]);}
 memcpy(p+40,m->title,strlen(m->title)+1);
 for(size_t i=0;i<count;++i)put_float(p+112+4*i,m->table[i]);
 put32(p+bytes-4,sum(p,bytes-4));*out=bytes;return p;
}
extern "C" Iq4Cube133*iq4_cube_decode_139(const void*data,size_t bytes){
 if(!data||bytes<212||bytes>116+65u*65u*65u*12u)return nullptr;const auto*p=(const uint8_t*)data;
 unsigned n=get32(p+12);if(memcmp(p,"IQ4LUTB1",8)||get32(p+8)!=bytes||n<2||n>65||
   bytes!=116+(size_t)n*n*n*12||get32(p+bytes-4)!=sum(p,bytes-4))return nullptr;
 const char*t=(const char*)p+40;const void*end=memchr(t,0,65);if(!end)return nullptr;
 for(size_t i=40+strlen(t)+1;i<112;++i)if(p[i])return nullptr;
 char quoted[140];size_t used=0;quoted[used++]='"';
 for(size_t i=0;t[i];++i){if(t[i]=='"'||t[i]=='\\')quoted[used++]='\\';quoted[used++]=t[i];}quoted[used++]='"';
 auto*m=(Iq4Cube133*)calloc(1,sizeof(Iq4Cube133));if(!m)return nullptr;m->n=n;
 bool ok=title({quoted,used},m->title)&&m->title[0];
 for(unsigned i=0;i<3;++i){m->lo[i]=get_float(p+16+4*i);m->hi[i]=get_float(p+28+4*i);
  ok=ok&&__builtin_isfinite(m->lo[i])&&__builtin_isfinite(m->hi[i])&&m->lo[i]>=-1e6f&&m->hi[i]<=1e6f;}
 const size_t count=(size_t)n*n*n*3;m->table=(float*)malloc(count*4);if(!m->table)ok=false;
 for(size_t i=0;i<count&&ok;++i){float v=get_float(p+112+4*i);ok=__builtin_isfinite(v)&&v>=-1e6f&&v<=1e6f;if(ok)m->table[i]=v;}
 if(ok)ok=axes(m);if(!ok){iq4_cube_free_133(m);return nullptr;}return m;
}
