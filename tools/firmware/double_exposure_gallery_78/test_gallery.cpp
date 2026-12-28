#define IQ4_JPEG_GALLERY_TEST
#include "gallery.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <string>
struct Range {uintptr_t start;size_t n;};static std::vector<Range> ranges;
static std::vector<unsigned char> original;
static uintptr_t cat,ifm,vec,records,nodes[2],fs[2],directory,context,thumb[2],preview[2],final_pool;
extern "C" int iq4_stock_jpeg_identify_157(const char*,Iq4JpegFileId157*out){
 *out={77,1,2,9,100,1,0};return 1;
}
extern "C" int iq4_stock_jpeg_matches_157(const char *root,const char *path,const Iq4JpegFileId157 *id,int fd){
 assert(fd==-1&&!strcmp(root,"/run/media/xqdcard/"));
 return !strcmp(path,"DCIM/100PHASE/IMG0001.JPG")&&id->mount==77&&id->directory==2&&id->inode==9;
}
#ifdef IQ4_REAL_JPEG_REPLAY77
#include <stdarg.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/syscall.h>
static const char *real_fixture77;
static unsigned actual_reads77,actual_opens77;
extern "C" long iq4_gallery_syscall_55(long n,...){
 va_list ap;va_start(ap,n);long a=va_arg(ap,long),b=va_arg(ap,long),c=va_arg(ap,long);va_end(ap);
 if(n==SYS_openat){assert(!strcmp((char*)b,"/run/media/xqdcard/DCIM/100PHASE/DE000002.JPG"));++actual_opens77;return open(real_fixture77,(int)c);}
 if(n==SYS_fstat)return fstat((int)a,(struct stat*)b);
 if(n==SYS_read){++actual_reads77;return read((int)a,(void*)b,(size_t)c);}
 if(n==SYS_lseek)return lseek((int)a,(off_t)b,(int)c);
 if(n==SYS_close)return close((int)a);abort();
}
#endif
static unsigned count=1,lease=0,entered=0,left=0,notifications=0,raw_enqueues=0,replies=0,enumerations=0,closes=0,invalidations=0;
static uintptr_t native_file_entry;static int broken=0,cancel_after=0,lock_depth=0;[[maybe_unused]] static uint32_t orientation=6;static std::string scenario;static unsigned full_decodes=0;
static bool directory_read_failure130=false;
static unsigned cancel_thumb_row157;
static uintptr_t alloc(size_t n){uintptr_t p=(uintptr_t)calloc(1,n);assert(p);ranges.push_back({p,n});return p;}
static bool covered(uintptr_t p,size_t n){for(auto&r:ranges)if(p>=r.start&&n<=r.n&&p-r.start<=r.n-n)return true;return false;}
template<class T>static T get(uintptr_t p){assert(covered(p,sizeof(T)));T v;memcpy(&v,(void*)p,sizeof v);return v;}
extern "C" int iq4_native_self_read_01(void*ctx,uintptr_t p,void*out,size_t n){assert(!ctx);
 if(directory_read_failure130&&p>=directory&&p<directory+14)return 0;
 if(scenario=="changing_directory_tail"&&p>=directory&&p<directory+14)
  ((unsigned char*)directory)[100]^=1;
 if(native_file_entry&&p>=native_file_entry&&n<=0x150&&p-native_file_entry<=0x150-n){memcpy(out,(void*)p,n);return 1;}
 if(n==4&&(p==0xf621fc||p==0xf62200||p==0xf62204||p==0xf62208)){const uint32_t v=p==0xf621fc?480:p==0xf62200?640:p==0xf62204?640*480*3:640*480;memcpy(out,&v,4);return 1;}
 if(covered(p,n)){memcpy(out,(void*)p,n);return 1;}
 if(p>=0x400000&&p+n<=0x400000+original.size()){memcpy(out,original.data()+p-0x400000,n);return 1;}return 0;
}
#ifndef IQ4_REAL_JPEG_REPLAY77
extern "C" int iq4_stock_jpeg_decoder_bound_55(void){return 1;}
#endif
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(uint32_t card){if(card!=11)return 0;if(scenario=="busy")return 0;assert(!lease);lease=card;++entered;return 1;}
extern "C" int iq4_stock_card_worker_safe_100(void){return !lease;}
extern "C" int iq4_stock_jpeg_gallery_card_present_55(uint32_t card){return card==11||scenario=="slow_first";}
int iq4_gallery_test_directory_55(const char*){abort();}
int iq4_gallery_test_missing_157(const char*){abort();}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(uint32_t card){assert(!lock_depth);return lease==card&&!broken;}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(uint32_t card){
 assert(lease==card);lease=0;++left;
 return ((scenario=="retire_leave"&&reservation157.slot)||scenario.find("release157_")==0)?-1:1;
}
#ifndef IQ4_REAL_JPEG_REPLAY77
extern "C" int iq4_stock_jpeg_probe_file_55(const char*path,int(*guard)(void*),void*ctx,Iq4JpegDecodeResult55*out){assert(strstr(path,"/DCIM/100PHASE/")&&strstr(path,".JPG"));if(guard(ctx)!=1)return 0;*out={4000,3000,0,0,0,orientation};return scenario=="badfile"?0:1;}
static int decode(const char*path,uint32_t w,uint32_t h,uint8_t*p,size_t cap,uint32_t stride,uint32_t maxw,uint32_t maxh,int(*guard)(void*),void*ctx,Iq4JpegDecodeResult55*out){
 assert(!lock_depth);++full_decodes;assert(strstr(path,".JPG")&&p&&stride>=maxw*3&&cap>0);if(guard(ctx)!=1)return 0;if(scenario=="entropyfail")return 0;
 uint32_t ow=maxw,oh=(uint32_t)((uint64_t)ow*h/w);if(oh>maxh){oh=maxh;ow=(uint32_t)((uint64_t)oh*w/h);}assert(ow&&oh&&(uint64_t)(oh-1)*stride+ow*3<=cap);
 for(uint32_t y=0;y<oh;++y){
  if(cancel_after&&y==1)put<uint8_t>(context+0x788,1);
  if(guard(ctx)!=1)return 0;
  if(cancel_thumb_row157&&y==cancel_thumb_row157)return IQ4_JPEG_DECODE_CANCEL55;
  for(uint32_t x=0;x<ow;++x){p[(size_t)y*stride+x*3]=(uint8_t)x;p[(size_t)y*stride+x*3+1]=(uint8_t)y;p[(size_t)y*stride+x*3+2]=88;}
 }
 *out={4000,3000,ow,oh,oh,orientation};return 1;
}
static unsigned file_loads146,file_disposes146;
extern "C" int iq4_jpeg_file_load_146(const char*p,int(*g)(void*),void*c,Iq4JpegFile146*f){
 assert(lease&&!lock_depth&&!f->bytes&&!f->size);if(g(c)!=1)return 0;
 f->size=strlen(p)+1;f->bytes=(uint8_t*)malloc(f->size);assert(f->bytes);memcpy(f->bytes,p,f->size);++file_loads146;return 1;
}
extern "C" void iq4_jpeg_file_dispose_146(Iq4JpegFile146*f){if(f->bytes){assert(lease);++file_disposes146;free(f->bytes);*f={};}}
extern "C" int iq4_stock_jpeg_probe_bytes_55(const uint8_t*p,size_t n,Iq4JpegDecodeResult55*r){assert(p&&n&&lease);*r={4000,3000,0,0,0,orientation};return scenario=="badfile"?0:1;}
extern "C" int iq4_stock_jpeg_decode_rgb_55(const uint8_t*p,size_t n,uint8_t*b,size_t cap,uint32_t st,uint32_t mw,uint32_t mh,int(*g)(void*),void*c,Iq4JpegDecodeResult55*r){assert(n&&file_loads146==file_disposes146+1);return decode((const char*)p,4000,3000,b,cap,st,mw,mh,g,c,r);}
extern "C" int iq4_stock_jpeg_decode_file_55(const char*p,uint8_t*b,size_t cap,uint32_t st,uint32_t mw,uint32_t mh,int(*g)(void*),void*c,Iq4JpegDecodeResult55*r){return decode(p,4000,3000,b,cap,st,mw,mh,g,c,r);}
extern "C" int iq4_stock_jpeg_decode_crop_file_55(const char*p,uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint8_t*b,size_t cap,uint32_t st,uint32_t mw,uint32_t mh,int(*g)(void*),void*c,Iq4JpegDecodeResult55*r){
 assert(x==200&&y==2000&&w==1200&&h==900);
 if(scenario=="shrunk_zoom157"){*r={3600,2400,0,0,0,orientation};return IQ4_JPEG_DECODE_BAD55;}
 return decode(p,w,h,b,cap,st,mw,mh,g,c,r);
}
#endif
extern "C" uintptr_t iq4_gallery_test_call_55(uintptr_t pc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t,uintptr_t,uintptr_t,uintptr_t){
 if(pc==0x411bc0){assert(b==cat+0x1c0);++lock_depth;return a;}if(pc==0x411bf4){assert(lock_depth>=1);--lock_depth;if(scenario=="retire_unlock"&&reservation157.slot)throw 157;return 0;}
 if(pc==0x48f4bc){assert(lock_depth>=1&&a==vec);return 4;}if(pc==0x48f4f0){assert(lock_depth>=1&&a==vec&&b<4);return records+40*b;}
 if(pc==0x827348){assert(!lock_depth);assert(a==fs[1]&&(!strcmp((char*)b,"DCIM/100PHASE/DE000002.JPG")||!strcmp((char*)b,"DCIM/100PHASE/IMG0001.JPG")));snprintf((char*)c,260,"/run/media/xqdcard/%s",(char*)b);return 1;}
 if(pc==0x48df80){native_file_entry=a;return a;}if(pc==0x48f36c){native_file_entry=0;return a;}
 if(pc==0x826010){assert(a==fs[1]&&!strcmp((char*)b,"DCIM/100PHASE/DE000002.JPG"));++enumerations;if(scenario=="missing")return 0;memset((void*)c,0,0x150);strcpy((char*)c,"DE000002.JPG");put<uint32_t>(c+0x104,8000);return 1;}
 if(pc==0x826080)return 0;if(pc==0x826388){++closes;return 0;}
 if(pc==0x709be4)return 123;if(pc==0x49037c)return 456;
 if(pc==0x48ae68){assert(a==cat&&b==2&&lock_depth==1&&entries[0].state==1&&entries[0].width==4000);{Lock55 reenter(cat+0x1c0);assert(catalog_shape(cat));}count=2;put<uint32_t>(cat+0x1b8,2);return 0;}
 if(pc==0x48b828){assert(!"no sort permitted during deferred append");return 0;}
 if(pc==0x48dce8){assert(b==nodes[0]||b==nodes[1]);put<uintptr_t>(a,thumb[b==nodes[1]]);return a;}
 if(pc==0x48dd9c){uintptr_t p;memcpy(&p,(void*)a,8);return p;}if(pc==0x48dd4c)return 0;
 if(pc==0x48dab0){assert(b==nodes[0]||b==nodes[1]);put<uintptr_t>(a,b);put<uintptr_t>(a+8,scenario=="null_preview"?0:preview[b==nodes[1]]);return a;}
 if(pc==0x48db64){uintptr_t pool;memcpy(&pool,(void*)(a+8),8);return pool;}
 if(pc==0x48db14){uintptr_t node;memcpy(&node,(void*)a,8);assert(node==nodes[0]||node==nodes[1]);return 0;}
 if(pc==0x70f2f8){assert(a==ifm+0x6c0);++notifications;return 0;}
 if(pc==0x48da14||pc==0x48d9e4){assert(a==nodes[0]);++invalidations;return 0;}
 if(pc==0x490288||pc==0x48fff8){assert(b);if(a==context+0x3b8||a==context+8)++raw_enqueues;else{assert(a==context+0x5a0||a==context+0x1e0);++replies;}return 0x99;}
 if(pc==0x487ab8){assert(a==cat);++notifications;return 0x55;}
 fprintf(stderr,"unexpected native fixture call %lx\n",(unsigned long)pc);abort();
}
static uintptr_t pool(uint32_t capacity,bool gray=false){uintptr_t p=alloc(0xa0);put<uint32_t>(p+0x38,capacity);uintptr_t pixels=alloc(capacity);put<uintptr_t>(p+0x40,pixels);Image55 im={0,0,0,0,pixels};memcpy((void*)(p+0x20),&im,sizeof im);if(gray){uintptr_t gp=alloc(640*480);put<uintptr_t>(p+0x88,gp);Image55 gi={9,0,0,0,gp};memcpy((void*)(p+0x70),&gi,sizeof gi);}return p;}
int main(int argc,char**argv){
#ifdef IQ4_REAL_JPEG_REPLAY77
 assert(argc==3);real_fixture77=argv[2];
#else
 assert(argc==2);
#endif
 scenario=argv[1];FILE*f=fopen("analysis/firmware/extracted/P1Linux_6.03.21.bin","rb");assert(f);original.resize(11874544);assert(fread(original.data(),1,original.size(),f)==original.size());fclose(f);
 cat=alloc(0x800);ifm=alloc(0x1000);vec=alloc(24);records=alloc(160);context=alloc(0x1000);directory=alloc(scenario=="short_directory"?14:260);strcpy((char*)directory,"DCIM/100PHASE");put<uintptr_t>(cat,0xb7ece0);put<uintptr_t>(cat+0x328,ifm);put<uintptr_t>(ifm,0xb7f960);put<uintptr_t>(ifm+0xfa8,cat);put<uintptr_t>(cat+0x1b0,vec);put<uint32_t>(cat+0x1a8,4);put<uint32_t>(cat+0x1b8,1);put<uintptr_t>(cat+0x4d0,context);
 for(unsigned i=0;i<2;++i){fs[i]=alloc(0x100);put<uintptr_t>(fs[i],0xd91450);strcpy((char*)(fs[i]+0x15),i?"/run/media/xqdcard/":"/run/media/sdcard/");put<uintptr_t>(cat+(i?0x7d0:0x7a0),fs[i]);put<uintptr_t>(cat+(i?0x7e0:0x7b0),directory);nodes[i]=alloc(0x100);put<uint32_t>(nodes[i]+0xd8,i);thumb[i]=pool(160000);put<uintptr_t>(thumb[i],0xdb5500);preview[i]=pool(640*480*3,true);put<uintptr_t>(preview[i],0xdb5668);put<uintptr_t>(preview[i]+0x10,nodes[i]);put<uintptr_t>(nodes[i]+0xa0,preview[i]);}
 final_pool=pool(1600*1200*3);strcpy((char*)records,"IMG0001.IIQ");put<uint8_t>(records+0xe,2);put<uint8_t>(records+0xd,0x5a);put<uint16_t>(records+0x10,0x21);put<uintptr_t>(records+0x20,nodes[0]);
 bound_catalog=cat;assert(iq4_stock_jpeg_only_gallery_bound_55());
 const char base[9]="DE000002",relative[27]="DCIM/100PHASE/DE000002.JPG";
 if(scenario=="absent_first"||scenario=="slow_first"){
  assert(iq4_de_gallery_offer_77(cat,10,base,relative));
  assert(iq4_de_gallery_offer_77(cat,11,base,relative));
  assert(iq4_de_gallery_drain_77()==(scenario=="slow_first"?3:0)&&!enumerations&&!lease);
  assert(iq4_de_gallery_drain_77()==2&&count==2&&enumerations==1&&entered==left&&!lease);
  if(scenario=="slow_first"){
   assert(iq4_de_gallery_pending_77()==1);scenario="absent_first";
   assert(iq4_de_gallery_drain_77()==0);
  }
  assert(!iq4_de_gallery_pending_77()&&iq4_stock_jpeg_gallery_cold_pending_55());
  for(auto&r:ranges)free((void*)r.start);return 0;
 }
 assert(iq4_de_gallery_offer_77(cat,11,base,relative)==1&&iq4_de_gallery_pending_77()==1);
 assert(iq4_de_gallery_offer_77(cat,11,base,relative)==1&&iq4_de_gallery_pending_77()==1);
 assert(!enumerations&&count==1&&!lease&&!entered);
 if(scenario.find("release157_")==0){
  broken=scenario=="release157_guard";
  directory_read_failure130=scenario=="release157_retry";
  if(scenario=="release157_changed")strcpy((char*)directory,"DCIM/101PHASE");
  assert(iq4_de_gallery_drain_77()==-1&&getHeld());
  assert(!iq4_de_gallery_pending_77()&&!lease&&!lock_depth&&entered==1&&left==1);
  assert(enumerations==(scenario=="release157_append")&&!raw_enqueues);
  for(auto&r:ranges)free((void*)r.start);
  return 0;
 }
 if(scenario=="directory_read_retry"){
  directory_read_failure130=true;
  assert(iq4_de_gallery_drain_77()==3&&iq4_de_gallery_pending_77()==1&&!enumerations&&!lease);
  directory_read_failure130=false;
 }
 if(scenario=="queue_busy"){
  pending_lock77=1;assert(!iq4_de_gallery_offer_77(cat,11,base,relative));pending_lock77=0;
  assert(iq4_stock_jpeg_gallery_cold_pending_55()&&iq4_de_gallery_pending_77()==1);
 }
 if(scenario=="busy"){assert(iq4_de_gallery_drain_77()==3&&iq4_de_gallery_pending_77()==1&&!enumerations);scenario="preview";}
 if(scenario=="full")put<uint32_t>(cat+0x1a8,1);
 if(scenario=="registry_full")for(auto&e:entries)e.state=1;
 if(scenario=="tail_owned")put<uintptr_t>(records+40+0x20,nodes[1]);
 if(scenario=="dir_changed")strcpy((char*)directory,"DCIM/101PHASE");
 if(scenario=="raw_collision")strcpy((char*)records,"DE000002.IIQ");
 if(scenario=="wrong_card")pending77[0].card=12;
 if(scenario=="malformed"){assert(!iq4_de_gallery_offer_77(cat,11,"../00002",relative));assert(!iq4_de_gallery_offer_77(cat,12,base,relative));assert(!iq4_de_gallery_offer_77(cat,11,base,"DCIM/100PHASE/IMG0002.JPG"));}
 if(scenario=="orientation_refresh157")orientation=1;
 const int added=iq4_de_gallery_drain_77();assert(!iq4_de_gallery_pending_77());
 if(scenario=="full"||scenario=="registry_full"||scenario=="tail_owned"||scenario=="dir_changed"||scenario=="raw_collision"||scenario=="wrong_card"||scenario=="missing"){
  assert(added==0&&count==1&&!replies&&!raw_enqueues&&iq4_stock_jpeg_gallery_cold_pending_55());goto done;}
 if(scenario!="badfile")assert(added==2);
 if(scenario=="dedup"){unsigned old=count;assert(iq4_de_gallery_offer_77(cat,11,base,relative));assert(iq4_de_gallery_drain_77()==1&&count==old);}

 if(scenario=="busy"){assert(count==1&&!enumerations&&!lease);goto done;}
 if(scenario=="badfile"){assert(count==1&&!entries[0].state);goto done;}
 assert(count==2&&get<uint8_t>(records+0xe)==2&&!strcmp((char*)records,"IMG0001.IIQ"));assert(!strcmp((char*)(records+40),"DE000002.JPG")&&get<uint8_t>(records+40+0xe)==16&&get<uint16_t>(records+40+0x10)==0x20);
 put<uintptr_t>(records+40+0x20,nodes[1]);assert(!iq4_stock_jpeg_gallery_is_photo_55(cat,nodes[0])&&iq4_stock_jpeg_gallery_is_photo_55(cat,nodes[1]));
 if(scenario=="replace_cached157"||scenario=="replace_foreign157"){
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],1)==1);
  assert(get<uint8_t>(preview[1]+8)&&get<uint16_t>(records+40+0x10)==0x22);
  const bool foreign=scenario=="replace_foreign157";
  if(foreign)put<uintptr_t>(preview[1]+0x10,nodes[0]);
  orientation=8;
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],0)==!foreign);
  assert(get<uint8_t>(preview[1]+8)==foreign);
  assert(get<uint16_t>(records+40+0x10)==(foreign?0x22:0x20));
  assert(get<uint32_t>(nodes[1]+0x70)==(foreign?90u:270u));
  assert(entries[0].orientation==(foreign?6u:8u));
  if(!foreign){
   assert((uint32_t)iq4_jpeg_preview_load_78(cat,nodes[1])==1);
   assert(get<uint8_t>(preview[1]+8)&&get<uint16_t>(records+40+0x10)==0x22);
  }
  goto done;
 }
 if(scenario=="orientation_refresh157"||scenario=="orientation_fit157"||
    scenario=="orientation_zoom157"||scenario=="orientation_preview157"){
  orientation=6;
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],0)==1);
  assert(get<uint32_t>(nodes[1]+0x70)==90&&entries[0].orientation==6);
  if(scenario=="orientation_refresh157")scenario="zoom";
  if(scenario=="orientation_fit157"){
   orientation=8;
   assert(iq4_jpeg_preview_load_78(cat,nodes[1])==(UINT64_C(1)<<32));
   assert(!get<uint8_t>(preview[1]+8)&&iq4_stock_jpeg_gallery_cold_pending_55());
   assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],1)==1);
   assert(get<uint32_t>(nodes[1]+0x70)==270&&entries[0].orientation==8);
   assert((uint32_t)iq4_jpeg_preview_load_78(cat,nodes[1])==1);goto done;
  }
 }
 if(scenario=="interrupted_thumb157"){
  const auto pool=thumb[1];
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],0)==1&&get<uint8_t>(pool+8)==1);
  cancel_thumb_row157=32;
  assert(!iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],0)&&!get<uint8_t>(pool+8)&&!lease);
  cancel_thumb_row157=0;
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],0)==1&&get<uint8_t>(pool+8)==1);
  goto done;
 }
 if(scenario=="recycled_jpeg"){
  const uintptr_t old=nodes[1];nodes[1]=alloc(0x100);put<uint32_t>(nodes[1]+0xd8,1);
  put<uintptr_t>(records+40+0x20,nodes[1]);put<uintptr_t>(nodes[1]+0xa0,preview[1]);put<uintptr_t>(preview[1]+0x10,nodes[1]);
  assert(!iq4_stock_jpeg_gallery_is_photo_55(cat,old));
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],1)==1);
  assert(get<uint8_t>(thumb[1]+8)&&get<uint8_t>(preview[1]+8)&&get<uint8_t>(nodes[1]+0x24));
  assert(iq4_jpeg_preview_load_78(cat,nodes[1])!=UINT64_MAX-1u);goto done;
 }
 if(scenario=="retire_leave"||scenario=="retire_unlock"){
  assert(iq4_stock_jpeg_gallery_prepare_retire_55(cat,nodes[0],0,11,71)==-1&&getHeld());
  assert(get<uint8_t>(records+0xe)==2&&!strcmp((char*)records,"IMG0001.IIQ"));
  assert(iq4_stock_jpeg_gallery_commit_retire_55(cat,nodes[0],0,11,71)==-1);
  assert(!iq4_stock_jpeg_only_gallery_bound_55());goto done;
 }
 if(scenario=="retire_abandon"){
  Iq4JpegFileId157 proof={77,1,2,9,100,1,0};
  auto matches=[&](uint64_t serial){
   return iq4_stock_jpeg_gallery_published_157(cat,nodes[0],11,"IMG0001",
     "DCIM/100PHASE/IMG0001.JPG",&proof,serial);
  };
  assert(matches(0)==1&&!matches(71));
  assert(iq4_stock_jpeg_gallery_prepare_retire_55(cat,nodes[0],0,11,71)==1);
  assert(matches(71)==1&&!matches(72));
  ++proof.inode;assert(!matches(71));--proof.inode;
  ++proof.directory;assert(!matches(71));--proof.directory;
  ++proof.mount;assert(!matches(71));--proof.mount;
  strcpy((char*)directory,"DCIM/101PHASE");assert(!matches(71));
  strcpy((char*)directory,"DCIM/100PHASE");assert(matches(71)==1);
  assert(!iq4_stock_jpeg_gallery_abandon_retire_157(nodes[0],11,72));
  assert(!iq4_stock_jpeg_gallery_abandon_retire_157(nodes[1],11,71));
  assert(!iq4_stock_jpeg_gallery_abandon_retire_157(nodes[0],10,71));
  assert(iq4_stock_jpeg_gallery_abandon_retire_157(nodes[0],11,71)==1&&!reservation157.slot);
  char name[13]="IMG0001.JPG";assert(!find(cat,name)&&get<uint8_t>(records+0xe)==2&&!strcmp((char*)records,"IMG0001.IIQ"));
  assert(iq4_stock_jpeg_gallery_prepare_retire_55(cat,nodes[0],0,11,72)==1);
  put<uint8_t>(records+0xe,16);
  assert(iq4_stock_jpeg_gallery_commit_retire_55(cat,nodes[0],0,11,71)==-1);
  assert(!iq4_stock_jpeg_gallery_abandon_retire_157(nodes[0],11,71));
  assert(iq4_stock_jpeg_gallery_commit_retire_55(cat,nodes[0],0,11,72)==1);
  assert(!iq4_stock_jpeg_gallery_abandon_retire_157(nodes[0],11,72));
  assert(!reservation157.slot&&iq4_stock_jpeg_gallery_is_photo_55(cat,nodes[0]));goto done;
 }
 if(scenario=="entropyfail"){assert(iq4_stock_jpeg_gallery_prepare_retire_55(cat,nodes[0],0,11,71)==0&&full_decodes==1&&get<uint8_t>(records+0xe)==2&&!strcmp((char*)records,"IMG0001.IIQ"));goto done;}
 if(scenario=="retire"||scenario=="ordinary_jpeg_only"){
  assert(iq4_stock_jpeg_gallery_prepare_retire_55(cat,nodes[0],0,11,71)==1&&full_decodes==1);assert(iq4_stock_jpeg_gallery_commit_retire_55(cat,nodes[0],0,11,71)==-1);assert(get<uint8_t>(records+0xe)==2);
  put<uint8_t>(records+0xe,16);assert(iq4_stock_jpeg_gallery_commit_retire_55(cat,nodes[0],0,11,71)==1);assert(!strcmp((char*)records,"IMG0001.JPG")&&get<uint8_t>(records+0xd)==0x5a&&get<uint16_t>(records+0x10)==0x20&&invalidations==2&&get<uint32_t>(nodes[0]+0x70)==90);if(scenario=="ordinary_jpeg_only"){assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[0],1)==1&&get<uint8_t>(thumb[0]+8)&&get<uint8_t>(preview[0]+8)&&get<uint8_t>(nodes[0]+0x24));assert(get<uint16_t>(records+0x10)==0x22);}goto done;
 }
 if(scenario=="metadata"||scenario=="thumb_then_fit"||scenario=="fit_load"||scenario=="null_preview"||scenario=="bad_pool"||scenario=="bad_gray"||scenario=="foreign_owner"||scenario=="corrupt_fit"){
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[0],1)==-2);
  const bool deferred=scenario!="metadata";
  assert(iq4_stock_jpeg_gallery_metadata_55(cat,nodes[1],deferred?0:1)==1);
  assert(get<uint32_t>(nodes[1]+0x38)==4000&&get<uint32_t>(nodes[1]+0x3c)==3000&&get<uint32_t>(nodes[1]+0x70)==90&&get<uint8_t>(nodes[1]+0x24)==1&&get<uint8_t>(thumb[1]+8)==1);
  if(deferred)assert(!get<uint8_t>(preview[1]+8));
  if(scenario=="bad_pool")put<uint32_t>(preview[1]+0x38,160000);
  if(scenario=="bad_gray")put<uintptr_t>(preview[1]+0x88,0);
  if(scenario=="foreign_owner")put<uintptr_t>(preview[1]+0x10,nodes[0]);
  if(scenario=="corrupt_fit")scenario="entropyfail";
  const uint64_t result=iq4_jpeg_preview_load_78(cat,nodes[1]);
  const bool bad=scenario=="null_preview"||scenario=="bad_pool"||scenario=="bad_gray"||scenario=="foreign_owner"||scenario=="entropyfail";
  assert(result==(bad?(UINT64_C(1)<<32):(UINT64_C(8)<<32)|1u));
  if(!bad){
   Image55 rgb=get<Image55>(preview[1]+0x20),gray=get<Image55>(preview[1]+0x70);
   assert(rgb.width==480&&rgb.height==360&&rgb.stride==1440&&gray.width==480&&gray.height==360&&gray.stride==480&&gray.format==9);
   assert(get<uint8_t>(preview[1]+8)==1&&get<float>(preview[1]+0x68)>8.3f&&get<float>(preview[1]+0x94)==1.0f&&!get<uint8_t>(preview[1]+0x90));
   for(unsigned y=0;y<rgb.height;y+=31)for(unsigned x=0;x<rgb.width;x+=29){const uint8_t*p=(const uint8_t*)(rgb.pixels+y*rgb.stride+x*3);assert(((uint8_t*)gray.pixels)[y*gray.stride+x]==(uint8_t)((77u*p[0]+150u*p[1]+29u*p[2]+128u)>>8));}
  }else assert(!get<uint8_t>(preview[1]+8));
  assert(iq4_jpeg_preview_load_78(cat,nodes[0])==UINT64_MAX-1u);goto done;
 }
 {uintptr_t request=alloc(0x88);put<uint32_t>(request+0x2c,640*480*3);put<uintptr_t>(request+0x40,preview[1]+0x20);put<uintptr_t>(request+0x48,preview[1]+0x70);put<uintptr_t>(request+0x50,nodes[1]);put<uintptr_t>(request+0x58,context+0x788);put<uint32_t>(request+0x7c,640);put<uint32_t>(request+0x80,480);
  if(scenario=="orientation_preview157"){
   orientation=8;
   assert(iq4_stock_jpeg_gallery_preview_enqueue_55(context+0x3b8,request)==0x99);
   assert(!get<uint8_t>(request)&&replies==1&&!raw_enqueues&&iq4_stock_jpeg_gallery_cold_pending_55());
   goto done;
  }
  if(scenario=="cancel")cancel_after=1;
  assert(iq4_stock_jpeg_gallery_preview_enqueue_55(context+0x3b8,request)==0x99);assert(replies==1&&!raw_enqueues&&get<uint8_t>(request)==(scenario=="cancel"?0:1));
  if(scenario=="cancel")goto done;
  assert(get<Image55>(preview[1]+0x20).width==640&&get<Image55>(preview[1]+0x70).format==9);put<uintptr_t>(request+0x50,nodes[0]);assert(iq4_stock_jpeg_gallery_preview_enqueue_55(context+0x3b8,request)==0x99&&raw_enqueues==1);
 }
 if(scenario=="zoom"||scenario=="orientation_zoom157"||scenario=="shrunk_zoom157"){
  uintptr_t r=alloc(0x80);Rect55 rect={0xb73b98,100,200,900,1200};memcpy((void*)(r+8),&rect,sizeof rect);float angle=90;memcpy((void*)(r+0x24),&angle,4);put<uint32_t>(r+0x2c,1600*1200*3);put<uintptr_t>(r+0x48,final_pool+0x20);put<uintptr_t>(r+0x58,nodes[1]);put<uintptr_t>(r+0x60,context+0x788);put<uint32_t>(r+0x68,1600);put<uint32_t>(r+0x6c,1200);
  if(scenario=="orientation_zoom157"||scenario=="shrunk_zoom157"){
   if(scenario=="orientation_zoom157")orientation=8;
   const unsigned before=raw_enqueues;
   assert(iq4_stock_jpeg_gallery_final_enqueue_55(context+8,r)==0x99&&!get<uint8_t>(r));
   assert(raw_enqueues==before&&iq4_stock_jpeg_gallery_cold_pending_55());goto done;
  }
  assert(iq4_stock_jpeg_gallery_final_enqueue_55(context+8,r)==0x99&&get<uint8_t>(r)==1);Image55 im=get<Image55>(final_pool+0x20);assert(im.width==900&&im.height==1200&&im.stride==2700);
 }
done:
#ifndef IQ4_REAL_JPEG_REPLAY77
 assert(file_loads146==file_disposes146);
#endif
#ifdef IQ4_REAL_JPEG_REPLAY77
 assert(actual_reads77&&actual_opens77>=2);printf("REAL JPEG file opens=%u reads=%u; original file.c/decode.c used\n",actual_opens77,actual_reads77);
#endif
 assert(!iq4_de_gallery_pending_77()&&!lease&&!lock_depth&&entered==left);printf("PASS gallery %s, scoped native service/decoder fixtures, entered=%u left=%u\n",argv[1],entered,left);for(auto&r:ranges)free((void*)r.start);return 0;
}
