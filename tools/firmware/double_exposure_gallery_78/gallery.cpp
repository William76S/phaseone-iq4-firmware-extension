/* 78: frozen55/61/77 body with exact native Preview-load contract restored. */
#include "../stock_jpeg_gallery_55/gallery.h"
#include "../f3_stock_jpeg_xqd_01/stock.h"
#include "../stock_jpeg_gallery_55/geometry.h"
#include "../stock_jpeg_gallery_55/pins.h"
#include "../stock_jpeg_gallery_55/cold_pins.h"
#include "preview_pins.h"
#include "../stock_jpeg_decode_55/decode.h"
#include "../stock_storage_router_55/gallery_lease.h"
#include "../native_runtime_01/self_read.h"
#if !defined(IQ4_JPEG_GALLERY_TEST) || defined(IQ4_DVFS_TEST117)
#include "../power_policy_117/runtime.h"
#endif
#include <string.h>
#ifndef IQ4_JPEG_GALLERY_TEST
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
extern "C" long iq4_gallery_syscall_55(long,...);
extern "C" int *iq4_f3_original_errno_location_03(void);
#endif

/* The only records owned here have real .JPG names and JPEG presence 16.
 * The registry is independent of the native RAW/card flag byte. Sorting may
 * change an index; every consumer resolves the native name/node again. */
struct Entry55 {
 uintptr_t catalog,node;uint32_t card,state,width,height,orientation;
 char name[13],raw_name[13],path[260];
 Iq4JpegFileId157 file;
};
/* A file may be replaced between directory scans. Associate the displayed
 * metadata with a single observed file. Unknown identity permits viewing,
 * but cannot authorize a later operation on an unrelated replacement. */
struct GalleryFile157 {
 Iq4JpegFileId157 first{};
 explicit GalleryFile157(const char*path){(void)iq4_stock_jpeg_identify_157(path,&first);}
 Iq4JpegFileId157 confirm(const char*path)const{
  Iq4JpegFileId157 now{};
  if(first.mount&&iq4_stock_jpeg_identify_157(path,&now)==1&&!memcmp(&first,&now,sizeof now))return now;
  return {};
 }
};
static Entry55 entries[1024];
/* Only the single admitted JPEG worker prepares a RAW retirement. The
 * catalog lock protects this association as well as the reserved slot. */
static struct { Entry55*slot;uint64_t serial; } reservation157;
static uintptr_t bound_catalog;
static uint32_t held;
static int getHeld(){return __atomic_load_n(&held,__ATOMIC_ACQUIRE)!=0;}
static void setHeld(){__atomic_store_n(&held,1,__ATOMIC_RELEASE);}
static uintptr_t catalog55(){return __atomic_load_n(&bound_catalog,__ATOMIC_ACQUIRE);}
struct Image55 {uint32_t format,width,height,stride;uintptr_t pixels;};
static_assert(sizeof(Image55)==24,"native ImageRGB layout");
struct Rect55 {uintptr_t vptr;int32_t x,y,width,height;};
static_assert(sizeof(Rect55)==24,"native Rectangle layout");
static int degrees(uint32_t orientation,uint32_t*out){
 switch(orientation){case 1:*out=0;return 1;case 3:*out=180;return 1;
 case 6:*out=90;return 1;case 8:*out=270;return 1;default:return 0;}
}
#ifdef IQ4_JPEG_GALLERY_TEST
extern "C" uintptr_t iq4_gallery_test_call_55(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
#endif
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,
 uintptr_t d=0,uintptr_t e=0,uintptr_t g=0,uintptr_t h=0){
#ifdef IQ4_JPEG_GALLERY_TEST
 return iq4_gallery_test_call_55(f,a,b,c,d,e,g,h);
#else
 return ((uintptr_t(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t))f)(a,b,c,d,e,g,h);
#endif
}
static int rd(uintptr_t p,void*out,size_t n){return p>=4096&&n&&p<=UINTPTR_MAX-n&&iq4_native_self_read_01(nullptr,p,out,n)==1;}
template<class T>static int stable(uintptr_t p,T*out){T second;return rd(p,out,sizeof(T))&&rd(p,&second,sizeof(T))&&!memcmp(out,&second,sizeof(T));}
template<class T>static void put(uintptr_t p,T v){memcpy((void*)p,&v,sizeof v);}
class Lock55 {alignas(8) unsigned char value[32];bool owns;public:
 explicit Lock55(uintptr_t mutex):value{},owns(false){call(0x411bc0,(uintptr_t)value,mutex);owns=true;}
 ~Lock55(){if(owns)try{call(0x411bf4,(uintptr_t)value);}catch(...){setHeld();}}
};
class Lease55 {uint32_t card;bool owns;public:
#if !defined(IQ4_JPEG_GALLERY_TEST) || defined(IQ4_DVFS_TEST117)
 /* Construct before card admission; destroy after its release. All owned
  * JPEG preview/decode/retirement work is synchronous inside this lease. */
 Iq4DvfsWork117 performance;
#endif
 explicit Lease55(uint32_t c):card(c),owns(false){int rc=iq4_stock_jpeg_gallery_card_enter_55(c);owns=rc==1;if(rc<0)setHeld();}
 ~Lease55(){if(owns&&iq4_stock_jpeg_gallery_card_leave_55(card)!=1)setHeld();}
 bool good()const{return owns&&!getHeld()&&iq4_stock_jpeg_gallery_card_guard_55(card)==1;}
};
static int name13(uintptr_t p,char out[13]){
 if(!rd(p,out,13))return 0;unsigned n=0;while(n<13&&out[n]){
  const unsigned char c=(unsigned char)out[n];if(c<'!'||c>126||c=='/'||c=='\\')return 0;++n;
 }return n>4&&n<13;
}
static int jpeg_name(const char*s){unsigned n=0;while(n<13&&s[n])++n;return n>4&&n<13&&!memcmp(s+n-4,".JPG",5);}
static int to_jpeg(const char*s,char out[13]){
 memcpy(out,s,13);unsigned n=0;while(n<13&&out[n])++n;
 if(n<=4||n>=13||memcmp(out+n-4,".IIQ",5))return 0;memcpy(out+n-4,".JPG",5);return 1;
}
static int catalog_shape(uintptr_t cat,uintptr_t*map=nullptr,uint32_t*count=nullptr){
 uintptr_t vt,ifm,back,vec;uint32_t n,max;
 if(!stable(cat,&vt)||vt!=0xb7ece0||!stable(cat+0x328,&ifm)||
    !stable(ifm,&vt)||vt!=0xb7f960||!stable(ifm+0xfa8,&back)||back!=cat||
    !stable(cat+0x1a8,&max)||!max||max>65535||!stable(cat+0x1b8,&n)||n>max||
    !stable(cat+0x1b0,&vec)||!vec||call(0x48f4bc,vec)<n)return 0;
 if(map)*map=vec;if(count)*count=n;return 1;
}
static uintptr_t record(uintptr_t cat,uint32_t index,uintptr_t node=0){
 uintptr_t vec,p,actual;uint32_t count;
 if(!catalog_shape(cat,&vec,&count)||index>=count)return 0;
 p=call(0x48f4f0,vec,index);if(!p||!stable(p+0x20,&actual)||(node&&actual!=node))return 0;
 return p;
}
static int card_fs(uintptr_t cat,uint32_t card,uintptr_t*fs,uintptr_t*relative){
 uintptr_t p,vt,path;char root[32];const char*expected=card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
 if((card!=10&&card!=11)||!stable(cat+(card==11?0x7d0:0x7a0),&p)||
    !stable(p,&vt)||vt!=0xd91450||!rd(p+0x15,root,sizeof root)||
    memcmp(root,expected,strlen(expected)+1)||!stable(cat+(card==11?0x7e0:0x7b0),&path))return 0;
 *fs=p;if(relative)*relative=path;return 1;
}
static int cold_read_directory55(uintptr_t dir,char out[220]);
static int directory_string_same130(uintptr_t dir,const char expected[220]);
static int resolved(uintptr_t cat,uint32_t card,const char*name,char out[260],const char*known_path=nullptr){
 uintptr_t fs,dir;char relative[260],directory[220];
 if(!card_fs(cat,card,&fs,&dir))return 0;
 const char*root=card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
 if(known_path){
  // Decoder row guards already own the exact path. Recheck its bounded
  // directory prefix in two reads instead of rediscovering NUL per pixel row.
  const size_t pn=strnlen(known_path,260),rn=strlen(root),nn=strlen(name);
  if(pn>=260||pn<rn+nn+2||memcmp(known_path,root,rn))return 0;
  const size_t dn=pn-rn-nn-1;
  if(dn>=sizeof directory||known_path[rn+dn]!='/'||strcmp(known_path+rn+dn+1,name))return 0;
  memcpy(directory,known_path+rn,dn);directory[dn]=0;
  if(!directory_string_same130(dir,directory))return 0;
 }else if(!cold_read_directory55(dir,directory))return 0;
 size_t dn=strlen(directory),nn=strlen(name);if(dn+nn+2>sizeof relative)return 0;
 memcpy(relative,directory,dn);relative[dn]='/';memcpy(relative+dn+1,name,nn+1);
 /* Resolve through the original FS current directory. No guessed DCIM path. */
 memset(out,0,260);if(call(0x827348,fs,(uintptr_t)relative,(uintptr_t)out)!=1)return 0;
 return !memcmp(out,root,strlen(root))&&memchr(out,0,260)&&strstr(out,"/DCIM/")&&strstr(out,".JPG");
}
static Entry55*find(uintptr_t cat,const char*name,uintptr_t node=0){
 for(auto&e:entries)if(e.state&&e.catalog==cat&&!memcmp(e.name,name,13)&&(!node||!e.node||e.node==node))return &e;
 return nullptr;
}
static Entry55*vacant(){for(auto&e:entries)if(!e.state)return &e;return nullptr;}
struct Guard55 {uintptr_t cat,node,rec,cancel;uint32_t card,index;char name[13],path[260];bool preparing;};
/* Caller explicitly owns cat+1c0.  No I/O/card wait occurs under this lock. */
static int guard_locked55(void*v){
 auto*g=(Guard55*)v;uint32_t index;char name[13];uintptr_t p;uint8_t flags;
 uint8_t stopped=0;
 if(getHeld()||(g->cancel&&(!stable(g->cancel,&stopped)||stopped))||
    !stable(g->node+0xd8,&index)||index!=g->index||
    !(p=record(g->cat,index,g->node))||p!=g->rec||!name13(p,name)||
    memcmp(name,g->name,13)||!stable(p+0xe,&flags)||
    (g->preparing?!(flags&6):((flags&6)||!(flags&16))))return 0;
 return 1;
}
static int guard55(void*v){
 auto*g=(Guard55*)v;char path[260];
 if(getHeld()||iq4_stock_jpeg_gallery_card_guard_55(g->card)!=1)return 0;
 /* Preparing uses a distinct real .JPG name, while the native record is IIQ. */
 if(g->preparing){char jpg[13];if(!to_jpeg(g->name,jpg)||!resolved(g->cat,g->card,jpg,path,g->path))return 0;}
 else if(!resolved(g->cat,g->card,g->name,path,g->path))return 0;
 if(memcmp(path,g->path,260))return 0;
 try{Lock55 lock(g->cat+0x1c0);return guard_locked55(v);}catch(...){setHeld();return 0;}
}
static int snapshot(uintptr_t cat,uintptr_t node,Guard55*g,Entry55*out,bool*has_preview=nullptr){
 uint32_t index;uintptr_t p;char name[13];uint8_t flags;uint16_t attr;
 if(!stable(node+0xd8,&index)||!(p=record(cat,index,node))||!name13(p,name)||!jpeg_name(name)||
    !stable(p+0xe,&flags)||(flags&6)||!(flags&16)||!stable(p+0x10,&attr)||(attr&1))return 0;
 /* The native node pool can evict/reassign a node without a card refresh.
  * Resolve the registered JPEG by exact catalog/name, then bind only the
  * current record's node (already checked above). Never dereference the old
  * token. Card/path and record/node are revalidated throughout actual I/O. */
 auto*e=find(cat,name);if(!e||e->state!=1)return 0;e->node=node;*out=*e;
 *g={};g->cat=cat;g->node=node;g->rec=p;g->card=e->card;g->index=index;
 if(has_preview)*has_preview=(attr&2u)!=0;
 memcpy(g->name,name,13);memcpy(g->path,e->path,260);return 1;
}
extern "C" int iq4_stock_jpeg_gallery_is_photo_55(uintptr_t cat,uintptr_t node){
 if(getHeld()||cat!=catalog55())return 0;try{Lock55 lock(cat+0x1c0);Guard55 g;Entry55 e;return snapshot(cat,node,&g,&e);}catch(...){setHeld();return 0;}
}
static int pool_image(uintptr_t descriptor,size_t capacity,Image55*out){
 uint32_t actual;uintptr_t owner_buffer;
 if(descriptor<0x20||!stable(descriptor,out)||out->format!=0||!out->pixels||
    !stable(descriptor+0x18,&actual)||actual!=capacity||
    !stable(descriptor+0x20,&owner_buffer)||owner_buffer!=out->pixels||
    capacity<3||capacity>32u*1024u*1024u)return 0;
 /* Capacity is from the actual native pool/request, never JPEG dimensions. */
 return out->pixels<=UINTPTR_MAX-capacity;
}
static int decode_image(Guard55*,uintptr_t,size_t,uint32_t,uint32_t,const int32_t*,Iq4JpegDecodeResult55*,uint32_t=0,const Iq4JpegFile146* =nullptr,const Entry55* =nullptr);
static int thumbnail(Guard55*g,uintptr_t node,const Iq4JpegFile146*file){
 alignas(8) uintptr_t handle[2]={};bool initialized=false;int good=0;
 try{call(0x48dce8,(uintptr_t)handle,node);initialized=true;
  uintptr_t pool=call(0x48dd9c,(uintptr_t)handle),vt;uint32_t capacity;
  if(pool&&stable(pool,&vt)&&vt==0xdb5500&&stable(pool+0x38,&capacity)&&capacity==160000){
   /* A reused pool may still advertise the previous thumbnail. Row-wise
    * decode can be cancelled after any row, leaving partial pixels. */
   put<uint8_t>(pool+8,0);
   Iq4JpegDecodeResult55 image={};good=decode_image(g,pool+0x20,capacity,180,180,nullptr,&image,0,file);
   if(good){float scale=(float)image.source_width/image.width;memcpy((void*)(pool+0x48),&scale,4);put<uint8_t>(pool+8,1);}
  }
  call(0x48dd4c,(uintptr_t)handle);initialized=false;
 }catch(...){setHeld();if(initialized)try{call(0x48dd4c,(uintptr_t)handle);}catch(...){setHeld();}return 0;}
 return good;
}
static int preview_cache78(Guard55*,uintptr_t,uint32_t*,const Iq4JpegFile146*,const Entry55*,bool=false);
struct ReplayFile146 {
 Iq4JpegFile146 value{};
 ~ReplayFile146(){iq4_jpeg_file_dispose_146(&value);}
 ReplayFile146()=default;ReplayFile146(const ReplayFile146&)=delete;ReplayFile146&operator=(const ReplayFile146&)=delete;
};
extern "C" int iq4_stock_jpeg_gallery_metadata_55(uintptr_t cat,uintptr_t node,uint32_t load_preview){
 if(getHeld()||cat!=catalog55())return -2;
 try{Guard55 g;Entry55 e;bool cached=false;
  {Lock55 lock(cat+0x1c0);if(!snapshot(cat,node,&g,&e,&cached))return -2;}
  Lease55 lease(e.card);if(!lease.good())return 0;
  GalleryFile157 observed(g.path);
  ReplayFile146 file;int rc=iq4_jpeg_file_load_146(g.path,guard55,&g,&file.value);
  if(rc< -1)setHeld();if(rc!=1)return 0;
  const auto id=observed.confirm(g.path);
  Iq4JpegDecodeResult55 meta={};rc=iq4_stock_jpeg_probe_bytes_55(file.value.bytes,file.value.size,&meta);
  uint32_t angle;
  if(rc< -1)setHeld();if(rc!=1||!degrees(meta.source_orientation,&angle)||!guard55(&g))return 0;
  // A thumbnail re-read can refer to a new file at the same path. Retire
  // the old fit image before publishing new metadata, without an extra
  // full entropy decode on thumbnail-only requests.
  if(cached&&!load_preview&&!preview_cache78(&g,node,nullptr,nullptr,nullptr,true))return 0;
  if(!thumbnail(&g,node,&file.value))return 0;
  uint32_t preview_scale=1;
  if(load_preview&&!preview_cache78(&g,node,&preview_scale,&file.value,nullptr))return 0;
  {Lock55 lock(cat+0x1c0);if(!guard_locked55(&g))return 0;
   /* A same-name file may have been replaced before the idle scan. Keep
    * native and registered dimensions together for subsequent zooms. */
   Entry55*entry=find(cat,e.name,node);
   if(!entry||entry->state!=1||entry->node!=node||entry->card!=e.card||
      memcmp(entry->path,e.path,sizeof e.path))return 0;
   entry->width=meta.source_width;entry->height=meta.source_height;entry->orientation=meta.source_orientation;
   entry->file=id;
   memcpy((void*)(node+0x25),e.name,13);put<uint32_t>(node+0x38,meta.source_width);
   put<uint32_t>(node+0x3c,meta.source_height);put<uint32_t>(node+0x70,angle);
   /* Unknown EXIF stays at the factory node defaults. No RAW metadata is
    * fabricated for a JPEG file. Its true image dimensions drive the LCD. */
   put<uint8_t>(node+0x24,1);
  }
  uintptr_t ifm;if(stable(cat+0x328,&ifm))call(0x70f2f8,ifm+0x6c0);return 1;
 }catch(...){setHeld();return 0;}
}
static int gray_image(Guard55*g,uintptr_t descriptor,uintptr_t rgb_descriptor,
 uint32_t width,uint32_t height){
 Image55 gray,rgb;uint32_t capacity;uintptr_t allocated;
 uintptr_t pool=rgb_descriptor-0x20;
 if(descriptor!=pool+0x70||!stable(0xf62208,&capacity)||!capacity||
    !stable(pool+0x88,&allocated)||!stable(descriptor,&gray)||gray.format!=9||
    !gray.pixels||gray.pixels!=allocated||(uint64_t)width*height>capacity||
    !stable(rgb_descriptor,&rgb)||rgb.width!=width||rgb.height!=height||rgb.stride<width*3)return 0;
 for(uint32_t y=0;y<height;++y){if(!guard55(g))return 0;for(uint32_t x=0;x<width;++x){
  const uint8_t*p=(const uint8_t*)(rgb.pixels+(size_t)y*rgb.stride+3u*x);
  ((uint8_t*)gray.pixels)[(size_t)y*width+x]=(uint8_t)((77u*p[0]+150u*p[1]+29u*p[2]+128u)>>8);
 }}
 gray.width=width;gray.height=height;gray.stride=width;
 memcpy((void*)descriptor,&gray,sizeof gray);return 1;
}
/* Original metadata w2 forces the node's Preview pool; the original caller
 * returns immediately and never reaches the asynchronous preview enqueue.
 * This borrows that same original handle and decodes the actual card JPEG.
 * No shared catalog fallback pool and no guessed allocation are adopted. */
static int preview_cache78(Guard55*g,uintptr_t node,uint32_t*integer_scale,const Iq4JpegFile146*file,const Entry55*expected,bool discard){
 alignas(8) uintptr_t handle[2]={};bool initialized=false;int good=0;
 try{call(0x48dab0,(uintptr_t)handle,node);initialized=true;
  uintptr_t pool=call(0x48db64,(uintptr_t)handle),vt,owner,bound;
  uint32_t capacity,native_capacity,maxw,maxh;
  if(pool&&stable(node+0xa0,&bound)&&bound==pool&&stable(pool+0x10,&owner)&&owner==node&&
     stable(pool,&vt)&&vt==0xdb5668&&stable(pool+0x38,&capacity)&&
     stable(0xf62204,&native_capacity)&&capacity==native_capacity&&
     stable(0xf621fc,&maxw)&&stable(0xf62200,&maxh)&&maxw&&maxh&&
     maxw<=3840&&maxh<=3840&&guard55(g)){
   // Clear both published readiness markers while the original handle
   // owns this pool. Never change another node's replacement descriptor.
   bool cleared=false;
   {Lock55 lock(g->cat+0x1c0);uint16_t attr;
    if(guard_locked55(g)&&stable(node+0xa0,&bound)&&bound==pool&&
       stable(pool+0x10,&owner)&&owner==node&&stable(g->rec+0x10,&attr)){
     put<uint8_t>(pool+8,0);put<float>(pool+0x68,0.0f);
     if(attr&2u)put<uint16_t>(g->rec+0x10,(uint16_t)(attr&~2u));
     cleared=true;
    }
   }
   /* Publish ready only after complete RGB and Gray output plus row/file guards. */
   Iq4JpegDecodeResult55 image={};
   if(discard)good=cleared;
   else if(cleared&&integer_scale&&decode_image(g,pool+0x20,capacity,maxw,maxh,nullptr,&image,0,file,expected)&&
      image.width&&image.height&&gray_image(g,pool+0x70,pool+0x20,image.width,image.height)&&guard55(g)){
    float sx=(float)image.source_width/image.width,sy=(float)image.source_height/image.height;
    const float scale=sx<sy?sx:sy;
    if(scale>=1.0f&&scale<=14204.0f){
     put<float>(pool+0x68,scale);put<float>(pool+0x94,1.0f);
     put<float>(pool+0x98,1.0f);put<float>(pool+0x9c,1.0f);put<uint8_t>(pool+0x90,0);
     {Lock55 lock(g->cat+0x1c0);uint16_t attr;
      if(guard_locked55(g)&&stable(node+0xa0,&bound)&&bound==pool&&
         stable(pool+0x10,&owner)&&owner==node&&stable(g->rec+0x10,&attr)){
       /* Same genuine Preview-available publication as stock488b34..488b6c. */
       put<uint16_t>(g->rec+0x10,(uint16_t)(attr|2u));
       put<uint8_t>(pool+8,1);*integer_scale=(uint32_t)scale;good=1;
      }
     }
    }
   }
  }
  call(0x48db14,(uintptr_t)handle);initialized=false;
 }catch(...){setHeld();if(initialized)try{call(0x48db14,(uintptr_t)handle);}catch(...){setHeld();}return 0;}
 return good;
}
extern "C" uint64_t iq4_jpeg_preview_load_78(uintptr_t cat,uintptr_t node){
 if(getHeld()||cat!=catalog55())return UINT64_MAX-1u;
 try{Guard55 g;Entry55 e;{Lock55 lock(cat+0x1c0);if(!snapshot(cat,node,&g,&e))return UINT64_MAX-1u;}
  Lease55 lease(e.card);uint32_t scale=1;
  if(!lease.good()||!preview_cache78(&g,node,&scale,nullptr,&e))return UINT64_C(1)<<32;
  return ((uint64_t)scale<<32)|1u;
 }catch(...){setHeld();return UINT64_C(1)<<32;}
}

static uintptr_t enqueue(uintptr_t queue,uintptr_t request,bool final){
 const uintptr_t original=final?0x48fff8:0x490288;
 uintptr_t node=0,image=0,cancel=0,context=0;uint32_t capacity=0,maxw=0,maxh=0;Guard55 g;Entry55 e;
 const unsigned node_off=final?0x58:0x50,cap_off=0x2c,image_off=final?0x48:0x40;
 if(!stable(request+node_off,&node)||!node||!catalog55())return call(original,queue,request);
 try{bool owned;{Lock55 lock(catalog55()+0x1c0);owned=snapshot(catalog55(),node,&g,&e);}
  if(!owned)return call(original,queue,request);
  /* An owned JPEG always produces a terminal native reply, even on error.
   * Never put it into a RAW worker whose reader rejects JPEG file magic. */
  uint8_t success=0;
  if(stable(catalog55()+0x4d0,&context)&&queue==context+(final?8:0x3b8)&&
     stable(request+cap_off,&capacity)&&stable(request+image_off,&image)&&
     stable(request+(final?0x60:0x58),&cancel)&&cancel==context+0x788&&
     stable(request+(final?0x68:0x7c),&maxw)&&stable(request+(final?0x6c:0x80),&maxh)){
   Lease55 lease(e.card);uint8_t stopped=1;int32_t crop[4];uint32_t angle=0;
   g.cancel=cancel;
   bool valid=true;
   if(final){Rect55 input={};float requested=0;uint32_t actual=0;
    valid=stable(request+8,&input)&&input.vptr==0xb73b98&&
      stable(request+0x24,&requested)&&degrees(e.orientation,&actual)&&
      (requested==0.0f||requested==(float)actual||(actual==270&&requested==-90.0f));
    if(valid){angle=requested==0.0f?0:actual;Iq4JpegGalleryRoi55 source={},display={};
     display={(uint32_t)input.x,(uint32_t)input.y,(uint32_t)input.width,(uint32_t)input.height};
     valid=input.x>=0&&input.y>=0&&input.width>0&&input.height>0&&
       iq4_jpeg_gallery_inverse_roi_55(e.width,e.height,angle,&display,&source)==1;
     Rect55 output={0xb73b98,(int32_t)source.x,(int32_t)source.y,(int32_t)source.width,(int32_t)source.height};
     crop[0]=output.x;crop[1]=output.y;crop[2]=output.width;crop[3]=output.height;
    }
   }
   if(valid&&lease.good()&&stable(cancel,&stopped)&&!stopped){
    Iq4JpegDecodeResult55 result={};
    if(decode_image(&g,image,capacity,maxw,maxh,final?crop:nullptr,&result,angle,nullptr,&e)){
     uintptr_t gray;
     if(final||(stable(request+0x48,&gray)&&gray_image(&g,gray,image,result.width,result.height))){
      if(!final){put<uint32_t>(request+0x18,result.source_width);put<uint32_t>(request+0x1c,result.source_height);
       const float one=1.0f;memcpy((void*)(request+0x6c),&one,4);memcpy((void*)(request+0x70),&one,4);memcpy((void*)(request+0x74),&one,4);put<uint8_t>(request+0x78,0);}
      success=1;
     }
    }
   }
  }
  put<uint8_t>(request,success);
  if(!context){setHeld();return 0;}return call(original,context+(final?0x1e0:0x5a0),request);
 }catch(...){setHeld();return 0;}
}
extern "C" uintptr_t iq4_stock_jpeg_gallery_preview_enqueue_55(uintptr_t queue,uintptr_t request){return enqueue(queue,request,false);}
extern "C" uintptr_t iq4_stock_jpeg_gallery_final_enqueue_55(uintptr_t queue,uintptr_t request){return enqueue(queue,request,true);}
static int decode_image(Guard55*g,uintptr_t descriptor,size_t capacity,
 uint32_t maxw,uint32_t maxh,const int32_t*crop,Iq4JpegDecodeResult55*out,uint32_t angle,
 const Iq4JpegFile146*file,const Entry55*expected){
 Image55 image;if(!pool_image(descriptor,capacity,&image)||!maxw||!maxh||maxw>3840||maxh>3840)return 0;
 if(angle!=0&&angle!=90&&angle!=180&&angle!=270)return 0;
 if(angle==90||angle==270){uint32_t swap=maxw;maxw=maxh;maxh=swap;}
 uint32_t stride=maxw*3;if((size_t)stride*maxh>capacity){maxh=(uint32_t)(capacity/stride);if(!maxh)return 0;}
 if(file&&crop)return 0;
 int rc=file?iq4_stock_jpeg_decode_rgb_55(file->bytes,file->size,(uint8_t*)image.pixels,capacity,stride,maxw,maxh,guard55,g,out):
  crop?iq4_stock_jpeg_decode_crop_file_55(g->path,crop[0],crop[1],crop[2],crop[3],
   (uint8_t*)image.pixels,capacity,stride,maxw,maxh,guard55,g,out):
   iq4_stock_jpeg_decode_file_55(g->path,(uint8_t*)image.pixels,capacity,stride,maxw,maxh,guard55,g,out);
 if(rc< -1)setHeld();
 if(rc==IQ4_JPEG_DECODE_BAD55&&crop&&expected&&out->source_width&&out->source_height&&
    (out->source_width!=expected->width||out->source_height!=expected->height)&&guard55(g))
  iq4_stock_jpeg_gallery_cold_dirty_55(g->cat);
 if(rc!=1||!guard55(g))return 0;
 if(expected&&(out->source_orientation!=expected->orientation||
    out->source_width!=expected->width||out->source_height!=expected->height)){
  /* An independent preview or zoom still uses the earlier metadata. Do not rotate or
   * publish these pixels. The next idle scan can refresh the record. */
  iq4_stock_jpeg_gallery_cold_dirty_55(g->cat);
  return 0;
 }
 if(angle){
  const uint32_t w=out->width,h=out->height,dw=(angle==180?w:h),dh=(angle==180?h:w);
  const size_t bytes=(size_t)dw*dh*3;if(bytes>capacity||bytes>32u*1024u*1024u)return 0;
  /* Only the already IDCT-reduced LCD image is transposed.  No source-sized
   * RGB allocation is made, including when a 37MP JPEG is being zoomed. */
  uint8_t*scratch=nullptr;try{scratch=new uint8_t[bytes];}catch(...){return 0;}
  bool good=iq4_jpeg_gallery_rotate_rgb_55((const uint8_t*)image.pixels,capacity,stride,w,h,angle,scratch,bytes,guard55,g)==1;
  for(uint32_t y=0;y<dh&&good;++y){if(!guard55(g)){good=false;break;}
   memcpy((void*)(image.pixels+(size_t)y*dw*3),scratch+(size_t)y*dw*3,(size_t)dw*3);
  }
  delete[]scratch;if(!good)return 0;out->width=dw;out->height=dh;stride=dw*3;
 }
 image.format=0;image.width=out->width;image.height=out->height;image.stride=stride;
 memcpy((void*)descriptor,&image,sizeof image);return 1;
}
static int published157(uintptr_t cat,uintptr_t node,uint32_t card,const char*base,
                        const char*relative,const Iq4JpegFileId157*id,uint64_t serial){
 if(getHeld()||!node||!base||!relative||!id||(card!=10&&card!=11)||cat!=catalog55())return 0;
 const size_t n=strnlen(base,9);
 if(!n||n>8||strnlen(relative,27)!=14+n+4||relative[13]!='/'||
    memcmp(relative+14,base,n)||memcmp(relative+14+n,".JPG",5))return 0;
 const char *root=card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
 const size_t rn=strlen(root);
 char expected[260]={},actual[260]={};
 memcpy(expected,root,rn);memcpy(expected+rn,relative,14+n+4);
 Lease55 lease(card);
 if(!lease.good()||!resolved(cat,card,relative+14,actual,expected)||strcmp(expected,actual)||
    iq4_stock_jpeg_matches_157(root,relative,id,-1)!=1||!lease.good()||
    !resolved(cat,card,relative+14,actual,expected)||strcmp(expected,actual))return 0;
 if(!serial)return 1;
 Lock55 lock(cat+0x1c0);Entry55*e=reservation157.slot;
 if(!e||reservation157.serial!=serial||e->state!=2||e->catalog!=cat||
    e->node!=node||e->card!=card||memcmp(e->path,expected,sizeof e->path))return 0;
 e->file=*id;
 return 1;
}
extern "C" int iq4_stock_jpeg_gallery_published_157(uintptr_t cat,uintptr_t node,uint32_t card,
 const char*base,const char*relative,const Iq4JpegFileId157*id,uint64_t serial){
 int ok=0;
 try{ok=published157(cat,node,card,base,relative,id,serial);}
 catch(...){setHeld();}
 return getHeld()?-1:ok;
}
static int prepare_retire157(uintptr_t cat,uintptr_t node,uint32_t index,uint32_t card,uint64_t serial){
 if(!serial||!iq4_stock_jpeg_only_gallery_bound_55()||cat!=catalog55())return 0;
 try{Lease55 lease(card);if(!lease.good())return getHeld()?-1:0;
  char raw[13],jpg[13],path[260];Guard55 g={};
  {Lock55 lock(cat+0x1c0);uintptr_t p=record(cat,index,node);uint8_t flags;
   if(!p||!name13(p,raw)||!to_jpeg(raw,jpg)||!stable(p+0xe,&flags)||!(flags&6))return 0;
   g.cat=cat;g.node=node;g.rec=p;g.index=index;g.card=card;g.preparing=true;
   memcpy(g.name,raw,13);
  }
  if(!resolved(cat,card,jpg,path))return 0;memcpy(g.path,path,260);
  /* Complete the real on-card entropy stream before any RAW inode is retired.
   * A private 180x180 display scratch never touches an existing RAW thumbnail
   * or allocates a source-sized RGB image.  File and row guards take the
   * catalog mutex only briefly; no mutex spans decoding or native RAW clear. */
  Iq4JpegDecodeResult55 meta={};uint8_t*scratch=nullptr;
  try{scratch=new uint8_t[180u*180u*3u];}catch(...){return 0;}
  int rc=iq4_stock_jpeg_decode_file_55(path,scratch,180u*180u*3u,180u*3u,
    180,180,guard55,&g,&meta);delete[]scratch;
  if(rc< -1){setHeld();return -1;}
  uint32_t angle;if(rc!=1||!meta.width||!meta.height||meta.rows!=meta.height||
    !degrees(meta.source_orientation,&angle)||!guard55(&g))return 0;
  Lock55 lock(cat+0x1c0);if(!guard_locked55(&g))return 0;
  if(reservation157.slot||find(cat,jpg))return 0;
  Entry55*e=vacant();if(!e)return 0;
  Entry55 prepared={};prepared.catalog=cat;prepared.node=node;prepared.card=card;prepared.state=2;
  prepared.width=meta.source_width;prepared.height=meta.source_height;prepared.orientation=meta.source_orientation;
  memcpy(prepared.name,jpg,13);memcpy(prepared.raw_name,raw,13);memcpy(prepared.path,path,260);*e=prepared;
  reservation157={e,serial};return 1;
 }catch(...){setHeld();return -1;}
}
extern "C" int iq4_stock_jpeg_gallery_prepare_retire_55(uintptr_t cat,uintptr_t node,uint32_t index,uint32_t card,uint64_t serial){
 /* Both the native unlock and the card lease destructor can enter Hold.
  * A pre-destructor return value must never authorize RAW cleanup. */
 const int result=prepare_retire157(cat,node,index,card,serial);
 return getHeld()?-1:result;
}
extern "C" int iq4_stock_jpeg_gallery_abandon_retire_157(uintptr_t node,uint32_t card,uint64_t serial){
 const uintptr_t cat=catalog55();
 if(getHeld()||!cat)return -1;
 try{Lock55 lock(cat+0x1c0);Entry55*e=reservation157.slot;
  if(!serial||!e||reservation157.serial!=serial||e->state!=2||e->catalog!=cat||
     e->node!=node||e->card!=card)return 0;
  *e={};reservation157={};
 }catch(...){setHeld();return -1;}
 return getHeld()?-1:1;
}
extern "C" int iq4_stock_jpeg_gallery_commit_retire_55(uintptr_t cat,uintptr_t node,uint32_t index,uint32_t card,uint64_t serial){
 if(getHeld()||cat!=catalog55())return -1;
 try{Lock55 lock(cat+0x1c0);uintptr_t p=record(cat,index,node);char raw[13],jpg[13];uint8_t flags;uint16_t attr;
  if(!p||!name13(p,raw)||!to_jpeg(raw,jpg)||!stable(p+0xe,&flags)||(flags&6)||!stable(p+0x10,&attr))return -1;
  Entry55*e=find(cat,jpg,node);if(!serial||!e||e!=reservation157.slot||reservation157.serial!=serial||
   e->state!=2||e->node!=node||e->card!=card||memcmp(e->raw_name,raw,13))return -1;
  uint32_t angle;if(!degrees(e->orientation,&angle))return -1;
  /* No file I/O/fallible decoding follows this exact ownership check. The
   * primary published JPEG replaces this retired RAW photo's native name. */
  memcpy((void*)p,e->name,13);put<uint8_t>(p+0xe,16);put<uint16_t>(p+0x10,(uint16_t)(attr&~1u));
  memcpy((void*)(node+0x25),e->name,13);put<uint32_t>(node+0x38,e->width);put<uint32_t>(node+0x3c,e->height);
  put<uint32_t>(node+0x70,angle);
  call(0x48da14,node);call(0x48d9e4,node);
  put<uint8_t>(node+0x24,0);e->state=1;reservation157={};
 }catch(...){setHeld();return -1;}
 return getHeld()?-1:1;
}
/* Cold reconstruction is deferred to the existing JPEG worker's idle wait.
 * The card notification itself must remain short and may precede binding. */
#include "../stock_jpeg_gallery_55/cold_scan.inc"
static int preview_pins78(){
 unsigned char data[64];for(const auto&p:PreviewPins78)for(size_t off=0;off<p.bytes;off+=sizeof data){
  size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;
  if(!rd(p.va+off,data,n)||memcmp(data,p.data+off,n))return 0;
 }
#ifndef IQ4_JPEG_GALLERY_TEST
 uint32_t opcode;const int64_t delta=(int64_t)(uintptr_t)&iq4_jpeg_preview_load_entry_78-INT64_C(0x488a0c);
 if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||
    !stable(0x488a0c,&opcode)||opcode!=(UINT32_C(0x14000000)|((uint32_t)(delta>>2)&0x3ffffff)))return 0;
#endif
 return 1;
}
static int pins55(){
 if(!preview_pins78())return 0;
 unsigned char data[64];for(const auto&p:JpegColdPins83)for(size_t off=0;off<p.bytes;off+=sizeof data){
  size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;
  if(!rd(p.va+off,data,n)||memcmp(data,p.data+off,n))return 0;
 }
 for(const auto&p:JpegGalleryPins55)for(size_t off=0;off<p.bytes;off+=sizeof data){
  size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;
  if(!rd(p.va+off,data,n)||memcmp(data,p.data+off,n))return 0;
 }
#ifndef IQ4_JPEG_GALLERY_TEST
 for(const auto&p:JpegGalleryHookPins55){uint32_t opcode;int64_t delta=(int64_t)p.target-(int64_t)p.va;
  if((delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||
     !stable(p.va,&opcode)||opcode!=(p.opcode|((uint32_t)(delta>>2)&0x3ffffff)))return 0;
 }
#endif
 return iq4_stock_jpeg_decoder_bound_55()==1;
}
extern "C" int iq4_stock_jpeg_gallery_bind_55(uintptr_t cat){
 if(getHeld()||!pins55())return 0;
 try{Lock55 lock(cat+0x1c0);if(!catalog_shape(cat))return 0;
  if(catalog55()&&catalog55()!=cat)return 0;__atomic_store_n(&bound_catalog,cat,__ATOMIC_RELEASE);
 }catch(...){setHeld();return 0;}
 /* Binding does not imply that the native DCIM directory/card lease is
  * ready. Keep the request until the original worker reaches an idle wait. */
 cold_request55();return !getHeld();
}
extern "C" int iq4_stock_jpeg_only_gallery_bound_55(void){
 uintptr_t cat=__atomic_load_n(&bound_catalog,__ATOMIC_ACQUIRE);
 if(getHeld()||!cat||!pins55())return 0;
 int ok=0;
 try{Lock55 lock(cat+0x1c0);ok=catalog_shape(cat);}catch(...){setHeld();return 0;}
 return !getHeld()&&ok;
}
extern "C" uintptr_t iq4_stock_jpeg_gallery_card_refresh_55(uintptr_t cat){
 if(cat==catalog55()&&!getHeld())cold_request55();
 /* 492d9c is after native enumeration/presence updates. The original type-4
  * notification runs exactly once; no directory scan blocks this observer. */
 return call(0x487ab8,cat);
}

/* Native DeleteFile has already retired the catalog record and may have freed
 * the node. retired_node is an identity token only: never dereference it or
 * look up the now-shifted catalog index. Original DeleteMarkedFiles already
 * holds cat+1c0 across DeleteFile; these APIs require that caller-owned mutex
 * and never lock it again. They do not invoke any native call or file I/O. */
extern "C" int iq4_stock_jpeg_gallery_delete_card_61(uintptr_t cat,
 uintptr_t retired_node,const char*name,uint32_t*card_out){
 if(!name||!card_out||getHeld()||!cat||cat!=catalog55()||!jpeg_name(name))return 0;
 Entry55*match=nullptr;
  for(auto&e:entries){
   if(e.state!=1||e.catalog!=cat||memcmp(e.name,name,13))continue;
   if((e.node&&e.node!=retired_node)||(e.card!=10&&e.card!=11)||match)return 0;
   match=&e;
  }
  if(!match)return 0;*card_out=match->card;return 1;
}
extern "C" int iq4_stock_jpeg_gallery_forget_deleted_61(uintptr_t cat,
 uintptr_t retired_node,const char*name,uint32_t card){
 if(!name||getHeld()||!cat||cat!=catalog55()||!jpeg_name(name)||(card!=10&&card!=11))return 0;
 Entry55*match=nullptr;
  for(auto&e:entries){
   if(e.state!=1||e.catalog!=cat||memcmp(e.name,name,13))continue;
   if((e.node&&e.node!=retired_node)||e.card!=card||match)return 0;
   match=&e;
  }
  if(!match)return 0;*match={};return 1;
}
extern "C" int iq4_stock_jpeg_gallery_delete_path_61(uintptr_t cat,
 uintptr_t retired_node,const char*name,uint32_t card,const char*absolute,
 const Iq4JpegFileId157*observed){
 if(!name||!absolute||getHeld()||!cat||cat!=catalog55()||!jpeg_name(name)||
    (card!=10&&card!=11)||!memchr(absolute,0,260))return 0;
 Entry55*match=nullptr;
  for(auto&e:entries){
   if(e.state!=1||e.catalog!=cat||memcmp(e.name,name,13))continue;
   if((e.node&&e.node!=retired_node)||e.card!=card||memcmp(e.path,absolute,260)||match)return 0;
   match=&e;
  }
  return match&&observed&&observed->mount&&observed->inode&&
   !memcmp(&match->file,observed,sizeof *observed);
}

struct Published77 {
 uintptr_t cat,fs,dir;uint32_t card;
 char directory[220],name[13],relative[260],path[260];
};
static int exact_name77(const char*base,char out[13]){
 if(!base||base[0]!='D'||base[1]!='E')return 0;
 for(unsigned i=2;i<8;++i)if(!((base[i]>='0'&&base[i]<='9')||
                            (base[i]>='A'&&base[i]<='Z')))return 0;
 if(base[8])return 0;memcpy(out,base,8);memcpy(out+8,".JPG",5);return 1;
}
static int relative27_77(const char*p){if(!p)return 0;for(unsigned i=0;i<26;++i)if(!p[i])return 0;return p[26]==0;}
/* Pure reads only: safe under the native catalog mutex. Directory mutations
 * must obey that same original mutex; no native resolver or card wait here. */
static int directory_same77(const Published77*g){
 uintptr_t fs,dir;
 return !getHeld()&&g->cat==catalog55()&&card_fs(g->cat,g->card,&fs,&dir)&&
  fs==g->fs&&dir==g->dir&&directory_string_same130(dir,g->directory);
}
static int published_guard77(void*v){
 auto*g=(Published77*)v;char path[260]={};
 if(!directory_same77(g)||iq4_stock_jpeg_gallery_card_guard_55(g->card)!=1)return 0;
 if(call(0x827348,g->fs,(uintptr_t)g->relative,(uintptr_t)path)!=1)return 0;
 return !memcmp(path,g->path,sizeof path)&&directory_same77(g);
}
static int prepare_published77(uintptr_t cat,uint32_t card,const char*base,
 const char*relative,Published77*g){
 *g={};g->cat=cat;g->card=card;
 if(!exact_name77(base,g->name)||!relative27_77(relative))return 0;
 if(!card_fs(cat,card,&g->fs,&g->dir)||!cold_read_directory55(g->dir,g->directory))return 3;
 const size_t dn=strlen(g->directory),rn=26;
 /* The existing publisher creates DCIM/<8-char folder>/<8-char name>.JPG. */
 if(dn!=13||memcmp(g->directory,"DCIM/",5)||rn!=26)return 0;
 for(unsigned i=5;i<13;++i){const char c=g->directory[i];
  if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')))return 0;
 }
 memcpy(g->relative,g->directory,dn);g->relative[dn]='/';memcpy(g->relative+dn+1,g->name,13);
 if(memcmp(relative,g->relative,27))return 0;
 const char*root=card==11?"/run/media/xqdcard/":"/run/media/sdcard/";
 const size_t rootn=strlen(root);memcpy(g->path,root,rootn);memcpy(g->path+rootn,g->relative,rn+1);
 return published_guard77(g)?1:3;
}
/* Same native tail-slot fields and counter publication as insert_jpeg55,
 * with an immutable published path and collision checks. Does not sort. */
static int append_published77(Published77*g,uintptr_t file){
 GalleryFile157 observed(g->path);
 Iq4JpegDecodeResult55 meta={};
 const int rc=iq4_stock_jpeg_probe_file_55(g->path,published_guard77,g,&meta);
 const auto id=rc==1?observed.confirm(g->path):Iq4JpegFileId157{};
 uint32_t angle;if(rc< -1){setHeld();return -1;}
 if(!published_guard77(g))return 3;
 if(rc!=1||!meta.source_width||!meta.source_height||
    !degrees(meta.source_orientation,&angle))return 0;
 Lock55 lock(g->cat+0x1c0);uintptr_t map,p;uint32_t count,max;
 if(!directory_same77(g))return 3;
 if(!catalog_shape(g->cat,&map,&count)||!stable(g->cat+0x1a8,&max))return 0;
 char raw[13];memcpy(raw,g->name,13);memcpy(raw+8,".IIQ",5);
 for(uint32_t i=0;i<count;++i){char existing[13];uint8_t flags;
  p=call(0x48f4f0,map,i);if(!name13(p,existing)||!stable(p+0xe,&flags))return 0;
  if(!memcmp(existing,raw,13))return 0;
  if(!memcmp(existing,g->name,13)){
   Entry55*e=find(g->cat,g->name);uintptr_t node;uint16_t attr;
   return e&&e->state==1&&e->card==g->card&&flags==16&&
    !memcmp(e->path,g->path,260)&&stable(p+0x10,&attr)&&!(attr&1)&&
    stable(p+0x20,&node)&&(!e->node||e->node==node)&&
    e->width==meta.source_width&&e->height==meta.source_height&&
    e->orientation==meta.source_orientation?1:0;
  }
 }
 /* A stale registry entry is a collision, not permission to adopt a file. */
 if(find(g->cat,g->name))return 0;
 Entry55*e=vacant();uint16_t attr;uintptr_t node;
 if(!e||count>=max||count>=call(0x48f4bc,map))return 0;
 p=call(0x48f4f0,map,count);
 if(!p||!stable(p+0x10,&attr)||attr||!stable(p+0x20,&node)||node)return 0;
 Entry55 next={};next.catalog=g->cat;next.card=g->card;next.state=1;
 next.file=id;
 next.width=meta.source_width;next.height=meta.source_height;next.orientation=meta.source_orientation;
 memcpy(next.name,g->name,13);memcpy(next.path,g->path,260);
 const uint32_t timestamp=(uint32_t)call(0x709be4,file+0x110);
 const uint32_t creation=(uint32_t)call(0x49037c,g->cat+0x4e0,0);
 memcpy((void*)p,g->name,13);put<uint8_t>(p+0xe,16);put<uint16_t>(p+0x10,0x20);
 put<uint32_t>(p+0x14,timestamp);put<uint32_t>(p+0x18,creation);*e=next;
 call(0x48ae68,g->cat,count+1);return 2;
}
static int register_published77(uintptr_t cat,uint32_t card,
 const char*base,const char*relative){
 if(getHeld()||!cat||cat!=catalog55()||(card!=10&&card!=11))return 0;
 int result=0;
 // Evaluate the final result after the lease destructor, including on
 // a failed guard or directory read. A failed release always enters Hold.
 try{
  Lease55 lease(card);Published77 g;
  result=lease.good()?prepare_published77(cat,card,base,relative,&g):3;
  if(result==1){
   result=0;
   alignas(8) unsigned char file[0x150]={};bool constructed=false,search=false;
   try{call(0x48df80,(uintptr_t)file);constructed=true;search=true;
    const int found=(int)call(0x826010,g.fs,(uintptr_t)g.relative,(uintptr_t)file);
    char name[13];uint32_t bytes;memcpy(&bytes,file+0x104,4);
    if(found==1&&!file[0x108]&&bytes>64&&name13((uintptr_t)file,name)&&
       !memcmp(name,g.name,13)&&published_guard77(&g))
     result=append_published77(&g,(uintptr_t)file);
    call(0x826388,g.fs,(uintptr_t)file);search=false;
    call(0x48f36c,(uintptr_t)file);constructed=false;
    if(result==0&&!published_guard77(&g))result=3;
   }catch(...){setHeld();result=-1;
    if(search)try{call(0x826388,g.fs,(uintptr_t)file);}catch(...){setHeld();}
    if(constructed)try{call(0x48f36c,(uintptr_t)file);}catch(...){setHeld();}
   }
  }
 }catch(...){setHeld();result=-1;}
 return getHeld()?-1:result;
}

/* The publisher only copies this bounded receipt. It never changes the
 * native record vector while 8e0f58 still has a photo index on its stack. */
struct Pending77 {uintptr_t catalog;uint32_t card;char base[9],relative[27];};
static Pending77 pending77[32];
static uint32_t pending_count77,pending_lock77;
class PendingLock77 {bool locked;public:
 PendingLock77():locked(false){uint32_t zero=0;locked=__atomic_compare_exchange_n(&pending_lock77,&zero,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
 ~PendingLock77(){if(locked)__atomic_store_n(&pending_lock77,0,__ATOMIC_RELEASE);}
 bool good()const{return locked;}
};
extern "C" unsigned iq4_de_gallery_pending_77(void){return __atomic_load_n(&pending_count77,__ATOMIC_ACQUIRE);}
extern "C" int iq4_de_gallery_offer_77(uintptr_t cat,uint32_t card,const char*base,const char*relative){
 char name[13];if(!cat||cat!=catalog55()||(card!=10&&card!=11)||
   !exact_name77(base,name)||!relative27_77(relative)||memcmp(relative,"DCIM/",5)||relative[13]!='/'||
   memcmp(relative+14,name,13))return 0;
 for(unsigned i=5;i<13;++i){char c=relative[i];if(!((c>='0'&&c<='9')||(c>='A'&&c<='Z')))return 0;}
 PendingLock77 lock;if(!lock.good()){cold_request55();return 0;}
 unsigned count=__atomic_load_n(&pending_count77,__ATOMIC_RELAXED);
 for(unsigned i=0;i<count;++i)if(pending77[i].catalog==cat&&pending77[i].card==card&&
    !memcmp(pending77[i].relative,relative,27))return 1;
 if(count>=32){cold_request55();return 0;}
 Pending77 next={};next.catalog=cat;next.card=card;memcpy(next.base,base,9);memcpy(next.relative,relative,27);
 pending77[count]=next;__atomic_store_n(&pending_count77,count+1,__ATOMIC_RELEASE);return 1;
}
extern "C" int iq4_de_gallery_drain_77(void){
 Pending77 work={};{PendingLock77 lock;if(!lock.good())return 3;
  if(!__atomic_load_n(&pending_count77,__ATOMIC_RELAXED))return 0;work=pending77[0];}
 /* No pending guard is held across card waits, codec I/O, the native mutex,
  * synchronous property observers, or lease cleanup. */
 // An explicitly absent card is reconciled by its next refresh. A busy
 // card keeps its exact receipt but must not starve another card's work.
 const int result=iq4_stock_jpeg_gallery_card_present_55(work.card)==0?
     0:register_published77(work.catalog,work.card,work.base,work.relative);
 /* A terminal refusal may follow a directory switch, an index rebuild or
  * a transient file probe. Reconcile the actual current folder independently
  * instead of silently losing the only notification of a published JPEG. */
 if(result==0&&!getHeld())cold_request55();
 PendingLock77 lock;if(!lock.good())return 3;
 unsigned count=__atomic_load_n(&pending_count77,__ATOMIC_RELAXED);
 if(!count||pending77[0].catalog!=work.catalog||pending77[0].card!=work.card||
    memcmp(pending77[0].relative,work.relative,27))return 3;
 for(unsigned i=1;i<count;++i)pending77[i-1]=pending77[i];
 if(result==3){pending77[count-1]=work;return 3;}
 pending77[count-1]={};
 __atomic_store_n(&pending_count77,count-1,__ATOMIC_RELEASE);return result;
}
