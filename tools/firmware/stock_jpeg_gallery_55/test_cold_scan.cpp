/* Production cold/bind/refresh code with explicit native/card/codec fixtures.
 * No camera, stock binary, real card root, RAW inode or decoder is accessed. */
#define IQ4_JPEG_GALLERY_TEST
#include "../double_exposure_gallery_78/gallery.cpp"
extern "C" int iq4_stock_jpeg_identify_157(const char*,Iq4JpegFileId157*out){
 *out={77,1,2,9,100,1,0};return 1;
}
extern "C" int iq4_stock_jpeg_matches_157(const char*,const char*,const Iq4JpegFileId157*,int){__builtin_trap();}
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include <stdexcept>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <filesystem>
#include <fstream>

struct Range55 {uintptr_t p;size_t n;};
struct File55 {std::string name;uint32_t bytes=8000;bool directory=false;};
static std::vector<Range55> memory55;
static std::vector<File55> files55[2];
static std::string mounts55[2],search_path55;
static DIR* native_search55;
static uintptr_t testcat55,testifm55,testvec55,testrecords55,testfs55[2],testdir55[2],native_file55;
static unsigned native_count55,present55[2],lease55,enters55,leaves55,enumerations55,search_closes55,sorts55,notifies55,probes55,invalidations55;
static unsigned cursor55,search_card55;static int locks55,busy55,removed55;static bool search55;
static std::string scenario55;
static bool directory_exists55;
static unsigned transient_reads157;
static bool interrupted157;
static bool worker_safe100=true;
static std::vector<std::string> probed_paths55;
static uintptr_t allocate55(size_t n){void*p=calloc(1,n);assert(p);memory55.push_back({(uintptr_t)p,n});return (uintptr_t)p;}
template<class T>static T value55(uintptr_t p){T v;memcpy(&v,(void*)p,sizeof v);return v;}
static uintptr_t node55(unsigned index){uintptr_t n=allocate55(0xe0);put<uint32_t>(n+0xd8,index);return n;}
static void native_record55(unsigned i,const char*name,uint8_t flags,uint16_t attr){
 const uintptr_t p=testrecords55+40*i;memset((void*)p,0,40);strcpy((char*)p,name);
 put<uint8_t>(p+0xe,flags);put<uint16_t>(p+0x10,attr);put<uintptr_t>(p+0x20,node55(i));
}
static bool readable55(uintptr_t p,size_t n){for(auto r:memory55)if(p>=r.p&&n<=r.n&&p-r.p<=r.n-n)return true;return false;}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
 if(!interrupted157&&scenario55=="enumeration_transient"&&p==testdir55[1]&&
    search55&&cold_work55.count==4){interrupted157=true;return 0;}
 if(p==testdir55[1] && (
   (scenario55=="inner_directory" && probes55==1 && locks55 && !transient_reads157) ||
   (scenario55=="after_append" && !locks55 && native_count55==3 && transient_reads157<2)
  )){ ++transient_reads157;return 0; }
 if(readable55(p,n)||(native_file55&&p>=native_file55&&n<=0x150&&p-native_file55<=0x150-n)){
  memcpy(out,(void*)p,n);
  if(scenario55=="directory_tail_changes"&&testdir55[1]&&p>=testdir55[1]&&p<testdir55[1]+260)
   ++*((uint8_t*)testdir55[1]+200);
  return 1;
 }
 /* Expected pin fixtures exercise binding without distributing stock bytes.
  * Matching a host fixture is not a target ABI/pin acceptance claim. */
 for(const auto&pin:JpegColdPins83)if(p>=pin.va&&n<=pin.bytes&&p-pin.va<=pin.bytes-n){
  memcpy(out,pin.data+p-pin.va,n);
  if(scenario55=="cold_contract_mismatch"&&p==0x8266b0)((uint8_t*)out)[0]^=1;
  return 1;
 }
 for(const auto&pin:JpegGalleryPins55)if(p>=pin.va&&n<=pin.bytes&&p-pin.va<=pin.bytes-n){memcpy(out,pin.data+p-pin.va,n);return 1;}
 for(const auto&pin:PreviewPins78)if(p>=pin.va&&n<=pin.bytes&&p-pin.va<=pin.bytes-n){memcpy(out,pin.data+p-pin.va,n);return 1;}
 return 0;
}
extern "C" int iq4_stock_jpeg_decoder_bound_55(){return 1;}
int iq4_gallery_test_missing_157(const char*path){
 assert(lease55&&!locks55);
 const char*relative=strstr(path,"DCIM/");
 assert(relative);
 const auto full=mounts55[lease55==11]+"/"+relative;
 struct stat st={};
 return ::lstat(full.c_str(),&st)!=0&&errno==ENOENT;
}
int iq4_gallery_test_directory_55(const char*path){assert(lease55&&!locks55);assert(strstr(path,"/DCIM/")&&!strstr(path,".JPG"));if(scenario55=="peer_directory"){
 const int i=lease55==11;
 const auto full=mounts55[i]+"/"+(char*)testdir55[i];
 struct stat info={};
 return ::lstat(full.c_str(),&info)==0 && S_ISDIR(info.st_mode);
 }
 return directory_exists55;}
extern "C" int iq4_stock_jpeg_gallery_card_present_55(uint32_t card){assert(!locks55);return present55[card==11];}
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(uint32_t card){
 assert(!locks55&&!lease55);if(!present55[card==11]||busy55)return 0;
 lease55=card;++enters55;return 1;
}
extern "C" int iq4_stock_card_worker_safe_100(void){return worker_safe100&&!lease55;}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(uint32_t card){assert(!locks55);
 if(scenario55=="format_cancel"&&native_count55==3&&!transient_reads157){++transient_reads157;return 0;}
 return card==lease55&&!removed55&&present55[card==11];}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(uint32_t card){assert(!locks55&&lease55==card&&!search55&&!native_file55);lease55=0;++leaves55;return 1;}
extern "C" int iq4_stock_jpeg_probe_file_55(const char*path,int(*guard)(void*),void*ctx,Iq4JpegDecodeResult55*out){
 assert(!locks55&&lease55&&!search55&&!native_file55);++probes55;probed_paths55.emplace_back(path);
 if(guard(ctx)!=1)return 0;
 if(scenario55=="directory_changed"&&probes55==1){strcpy((char*)testdir55[1],"DCIM/101PHASE");return guard(ctx)==1;}
 if(scenario55=="removed"&&probes55==1){present55[1]=0;removed55=1;return guard(ctx)==1;}
 if(scenario55=="probe_unknown")return -2;
 if(scenario55=="probe_transient"&&probes55==5){interrupted157=true;return -1;}
 if(strstr(path,"BADFILE.JPG")||strstr(path,"BR0001.JPG"))return 0;
 *out={4000,3000,0,0,0,scenario55=="bad_orientation"?2u:6u};return 1;
}
extern "C" int iq4_jpeg_file_load_146(const char*,int(*)(void*),void*,Iq4JpegFile146*){abort();}
extern "C" void iq4_jpeg_file_dispose_146(Iq4JpegFile146*){abort();}
extern "C" int iq4_stock_jpeg_probe_bytes_55(const uint8_t*,size_t,Iq4JpegDecodeResult55*){abort();}
extern "C" int iq4_stock_jpeg_decode_rgb_55(const uint8_t*,size_t,uint8_t*,size_t,uint32_t,uint32_t,uint32_t,int(*)(void*),void*,Iq4JpegDecodeResult55*){abort();}
extern "C" int iq4_stock_jpeg_decode_file_55(const char*,uint8_t*,size_t,uint32_t,uint32_t,uint32_t,int(*)(void*),void*,Iq4JpegDecodeResult55*){abort();}
extern "C" int iq4_stock_jpeg_decode_crop_file_55(const char*,uint32_t,uint32_t,uint32_t,uint32_t,uint8_t*,size_t,uint32_t,uint32_t,uint32_t,int(*)(void*),void*,Iq4JpegDecodeResult55*){abort();}
/* Real, private temporary directories model the exact Linux-style native
 * stat/opendir/readdir boundary; they never use the camera's card roots.
 * In particular a literal wildcard path must fail even when JPGs exist. */
static void materialize55(unsigned card){
 namespace fs=std::filesystem;
 fs::remove_all(mounts55[card]);
 const auto directory=fs::path(mounts55[card])/(char*)testdir55[card];
 fs::create_directories(directory);
 for(const auto&item:files55[card]){
  if(item.name.find('/')!=std::string::npos||item.name.find('\\')!=std::string::npos)continue;
  const auto path=directory/item.name;
  if(item.directory)fs::create_directory(path);
  else{std::ofstream out(path,std::ios::binary);assert(out);
   if(item.bytes){out.seekp(item.bytes-1);out.put(0);}assert(out.good());}
 }
}
static int enumerated55(uintptr_t file){
 assert(native_search55);const auto*item=::readdir(native_search55);if(!item)return 0;
 struct stat status={};const auto path=search_path55+"/"+item->d_name;
 assert(::stat(path.c_str(),&status)==0);memset((void*)file,0,0x150);
 assert(strlen(item->d_name)<0x104);strcpy((char*)file,item->d_name);
 put<uintptr_t>(file+0x140,(uintptr_t)native_search55);
 put<uint32_t>(file+0x104,(uint32_t)status.st_size);put<uint8_t>(file+0x108,S_ISDIR(status.st_mode));return 1;
}
extern "C" uintptr_t iq4_gallery_test_call_55(uintptr_t pc,uintptr_t a,uintptr_t b,uintptr_t c,uintptr_t,uintptr_t,uintptr_t,uintptr_t){
 if(pc==0x411bc0){assert(b==testcat55+0x1c0);++locks55;return a;}
 if(pc==0x411bf4){assert(locks55);--locks55;return 0;}
 if(pc==0x48f4bc){assert(locks55&&a==testvec55);return 32;}
 if(pc==0x48f4f0){assert(locks55&&a==testvec55&&b<32);return testrecords55+40*b;}
 if(pc==0x827348){
  assert(!locks55&&lease55);const unsigned i=lease55==11;assert(a==testfs55[i]);
  const char*relative=(const char*)b;assert(!memcmp(relative,(void*)testdir55[i],strlen((char*)testdir55[i])));
  snprintf((char*)c,260,"/run/media/%scard/%s",i?"xqd":"sd",relative);
  if(scenario55=="wrong_resolver")strcpy((char*)c,"/run/media/xqdcard/DCIM/OTHERDIR/IMG0002.JPG");return 1;
 }
 if(pc==0x48df80){assert(!native_file55&&!locks55);native_file55=a;return a;}
 if(pc==0x48f36c){assert(native_file55==a&&!search55);native_file55=0;return a;}
 if(pc==0x826010){
  assert(!locks55&&lease55&&!search55&&c==native_file55);search55=true;search_card55=lease55==11;cursor55=0;
  assert(a==testfs55[search_card55]);++enumerations55;materialize55(search_card55);
  search_path55=mounts55[search_card55]+"/"+(char*)b;
  struct stat status={};
  if(::stat(search_path55.c_str(),&status)!=0)return 0;
  assert(S_ISDIR(status.st_mode));
  strcpy((char*)c,"100PHASE");put<uint8_t>(c+0x108,1);
  if(scenario55=="open_failed")return 1; /* Native stat succeeds, opendir fails. */
  native_search55=::opendir(search_path55.c_str());assert(native_search55);
  put<uintptr_t>(c+0x140,(uintptr_t)native_search55);
  /* Native FindFirst reports success after stat/opendir even if its first
   * FindNext reaches EOF; directory fields then remain the initial result. */
  if(!enumerated55(c)){strcpy((char*)c,"100PHASE");put<uint8_t>(c+0x108,1);}return 1;
 }
 if(pc==0x826080){assert(search55&&native_search55&&b==native_file55);
  if(scenario55=="search_throw")throw std::runtime_error("native next fixture");++cursor55;return enumerated55(b);
 }
 if(pc==0x826388){assert(search55&&b==native_file55);
  if(native_search55){assert(::closedir(native_search55)==0);native_search55=nullptr;}
  put<uintptr_t>(b+0x140,0);search55=false;++search_closes55;return 0;}
 if(pc==0x709be4){assert(search55&&a==native_file55+0x110);return 1000+cursor55;}
 if(pc==0x49037c){assert(locks55&&a==testcat55+0x4e0);return 456;}
 if(pc==0x48ae68){
  assert(locks55==1&&a==testcat55&&b==native_count55+1);
  /* Synchronous native observers can reenter this recursive catalog lock. */
  {Lock55 nested(testcat55+0x1c0);assert(catalog_shape(testcat55));}
  native_count55=(unsigned)b;put<uint32_t>(testcat55+0x1b8,native_count55);
  put<uintptr_t>(testrecords55+40*(b-1)+0x20,node55((unsigned)b-1));return 0;
 }
 if(pc==0x48b828){
  assert(locks55==1&&a==testcat55&&!search55);++sorts55;
  std::vector<std::array<unsigned char,40>> sorted(native_count55);
  for(unsigned i=0;i<native_count55;++i)memcpy(sorted[i].data(),(void*)(testrecords55+40*i),40);
  std::sort(sorted.begin(),sorted.end(),[](const auto&l,const auto&r){return strcmp((char*)l.data(),(char*)r.data())<0;});
  for(unsigned i=0;i<native_count55;++i){memcpy((void*)(testrecords55+40*i),sorted[i].data(),40);
   const uintptr_t node=value55<uintptr_t>(testrecords55+40*i+0x20);if(node)put<uint32_t>(node+0xd8,i);
  }return 0;
 }
 if(pc==0x487ab8){assert(!locks55&&!lease55&&a==testcat55&&!search55);++notifies55;return 0x55;}
 if(pc==0x48da14||pc==0x48d9e4){assert(locks55&&readable55(a,0xe0));++invalidations55;return 0;}
 fprintf(stderr,"unexpected cold native fixture %lx\n",(unsigned long)pc);abort();
}
static void reset55(const char*scenario){
 assert(!native_search55);
 for(const auto&mount:mounts55)if(!mount.empty())std::filesystem::remove_all(mount);
 for(unsigned i=0;i<2;++i){char temporary[]="/tmp/iq4-cold-gallery-XXXXXX";
  const char*created=::mkdtemp(temporary);assert(created);mounts55[i]=created;}
 search_path55.clear();
 for(auto r:memory55)free((void*)r.p);memory55.clear();scenario55=scenario;
 memset(entries,0,sizeof entries);held=0;bound_catalog=0;cold_finish55();cold_requests55=cold_running55=0;
 cold_preferred157=transient_reads157=0;
 native_file55=0;native_count55=2;present55[0]=0;present55[1]=1;
 lease55=enters55=leaves55=enumerations55=search_closes55=sorts55=notifies55=probes55=invalidations55=0;
 locks55=busy55=removed55=0;search55=false;directory_exists55=true;probed_paths55.clear();
 worker_safe100=true;
 testcat55=allocate55(0x800);testifm55=allocate55(0x1000);testvec55=allocate55(24);testrecords55=allocate55(32*40);
 put<uintptr_t>(testcat55,0xb7ece0);put<uintptr_t>(testcat55+0x328,testifm55);
 put<uintptr_t>(testifm55,0xb7f960);put<uintptr_t>(testifm55+0xfa8,testcat55);
 put<uintptr_t>(testcat55+0x1b0,testvec55);put<uint32_t>(testcat55+0x1a8,32);put<uint32_t>(testcat55+0x1b8,2);
 for(unsigned i=0;i<2;++i){testfs55[i]=allocate55(0x100);testdir55[i]=allocate55(260);
  put<uintptr_t>(testfs55[i],0xd91450);strcpy((char*)(testfs55[i]+0x15),i?"/run/media/xqdcard/":"/run/media/sdcard/");
  strcpy((char*)testdir55[i],"DCIM/100PHASE");put<uintptr_t>(testcat55+(i?0x7d0:0x7a0),testfs55[i]);put<uintptr_t>(testcat55+(i?0x7e0:0x7b0),testdir55[i]);
 }
 native_record55(0,"IMG0001.IIQ",2,0x21);native_record55(1,"BR0001.IIQ",4,0x21);
 files55[1]={{"IMG0001.JPG"},{"IMG0002.JPG"},{"DE000003.JPG"},{"BR0001.JPG"},
             {"IGNORE.IIQ"},{"FOLDER",8000,true},{"SMALL.JPG",32},{"BADFILE.JPG"},{"lower.jpg"},{"../BAD.JPG"}};
 files55[0]=files55[1];
}
static void drain55(){unsigned turns=0;while(iq4_stock_jpeg_gallery_cold_pending_55()){
 assert(++turns<=300);assert(iq4_stock_jpeg_gallery_cold_drain_55()>=0);assert(!lease55&&!locks55&&!search55&&!native_file55);
}}
static uintptr_t record_named55(const char*name){for(unsigned i=0;i<native_count55;++i)if(!strcmp((char*)(testrecords55+40*i),name))return testrecords55+40*i;return 0;}
static void unchanged_raw55(const unsigned char*before){
 for(unsigned i=0;i<2;++i){const char*name=i?"BR0001.IIQ":"IMG0001.IIQ";const uintptr_t p=record_named55(name);assert(p);unsigned char actual[40];memcpy(actual,(void*)p,40);
  // Only validated companion presence may change; RAW and all other bytes stay exact.
  if(i==0)actual[0xe]&=(unsigned char)~16u;
  assert(!memcmp(actual,before+40*i,40));
  const uintptr_t node=value55<uintptr_t>(p+0x20);assert(!iq4_stock_jpeg_gallery_is_photo_55(testcat55,node));
 }
}
static Entry55* entry_named55(const char*name,uintptr_t node=0){char padded[13]={};strcpy(padded,name);return find(testcat55,padded,node);}
static void own55(const char*name,uint32_t card){const uintptr_t p=record_named55(name);assert(p);
 assert(value55<uint8_t>(p+0xe)==16&&value55<uint16_t>(p+0x10)==0x20);
 const uintptr_t node=value55<uintptr_t>(p+0x20);assert(iq4_stock_jpeg_gallery_is_photo_55(testcat55,node));
 const Entry55*e=entry_named55(name,node);assert(e&&e->card==card&&e->node==node);
 assert(strstr(e->path,card==11?"/run/media/xqdcard/DCIM/":"/run/media/sdcard/DCIM/"));
 unsigned matches=0;for(const auto&item:entries)if(item.state&&item.catalog==testcat55&&!strcmp(item.name,name))++matches;assert(matches==1);
}
int main(){unsigned cases=0;
 for(unsigned bad:{1u,0u})for(bool missing:{false,true}){
  reset55("peer_directory");
  const unsigned good=1-bad;
  present55[0]=present55[1]=1;
  files55[bad].clear();
  files55[good]={{"DE000003.JPG"}};
  materialize55(good);
  if(!missing)materialize55(bad);
  if(bad==0)present55[good]=0; // XQD is inserted while the SD request is outstanding.
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55)==1);
  if(bad==0){
   assert(iq4_stock_jpeg_gallery_cold_drain_55()==3);
   assert(iq4_stock_jpeg_gallery_cold_drain_55()>=0);
   present55[good]=1;assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);
  }
  for(unsigned i=0;i<8;i++){
   if(i==4)assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);
   if(iq4_stock_jpeg_gallery_cold_pending_55())assert(iq4_stock_jpeg_gallery_cold_drain_55()>=0);
   assert(!getHeld()&&!lease55&&!locks55&&!search55&&!native_file55&&enters55==leaves55&&enumerations55==search_closes55);
  }
  const bool ok=!!record_named55("DE000003.JPG");
  if(ok)own55("DE000003.JPG",10+good);
  assert(ok);

  if(missing)materialize55(bad);
  drain55();own55("DE000003.JPG",10+good);++cases;
 }
 for(auto scenario:{"format_cancel","inner_directory","after_append"}){
  reset55(scenario);files55[1]={{"DE000003.JPG"}};
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55));drain55();
  own55("DE000003.JPG",11);
  assert(transient_reads157&&sorts55==1&&notifies55==1&&!getHeld());
  assert(enters55==leaves55&&search_closes55==enumerations55);++cases;
 }
 for(auto scenario:{"enumeration_transient","probe_transient"}){
  reset55(scenario);interrupted157=false;files55[1].clear();
  for(unsigned i=0;i<9;++i){char name[13];snprintf(name,sizeof name,"J%07u.JPG",i);files55[1].push_back({name});}
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55));drain55();
  assert(interrupted157&&native_count55==11&&enters55==leaves55&&search_closes55==enumerations55);
  for(const auto&file:files55[1])own55(file.name.c_str(),11);
  ++cases;
 }
 for(unsigned source:{0u,1u})for(unsigned replacement=0;replacement<4;++replacement){
  const bool remounted=replacement!=0;
  reset55("coalesced_card_swap");const unsigned target=1-source;
  present55[source]=1;present55[target]=0;files55[source]={{"DE000003.JPG"}};
  files55[target]={{"DE000003.JPG"},{"NEW00001.JPG"}};
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55));drain55();own55("DE000003.JPG",10+source);
  present55[source]=0;native_count55=0;put<uint32_t>(testcat55+0x1b8,0);
  memset((void*)testrecords55,0,32*40);
  assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);present55[target]=1;
  if(remounted){
   files55[source]={{"FRESH001.JPG"}};present55[source]=1;
   if(replacement>=2){
    // The native refresh may already have reconstructed this JPEG under
    // another node before the idle scan observes the rapid card swap.
    native_record55(0,"DE000003.JPG",16,0x20);native_count55=1;
    put<uint32_t>(testcat55+0x1b8,1);
    if(replacement==3)files55[source].push_back({"DE000003.JPG"});
   }
  }
  assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);drain55();
  const unsigned owner=10+(replacement==3?source:target);
  own55("DE000003.JPG",owner);own55("NEW00001.JPG",10+target);
  assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);drain55();
  own55("DE000003.JPG",owner);
  if(remounted)own55("FRESH001.JPG",10+source);
  assert(native_count55==(remounted?3u:2u)&&enters55==leaves55&&!getHeld());++cases;
 }
 // A route switch clears presence while the JPEG node pool evicts a
 // cached entry. Only a still-valid record may acquire the new node.
 for(unsigned change:{0u,1u,2u,3u}){
  reset55("route_and_eviction");files55[1]={{"DE000003.JPG"}};
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55));drain55();own55("DE000003.JPG",11);
  const auto p=record_named55("DE000003.JPG"),old=value55<uintptr_t>(p+0x20);
  const unsigned index=value55<uint32_t>(old+0xd8);
  const auto node=node55(index+unsigned(change==2));
  put<uint8_t>(p+0xe,0);put<uintptr_t>(p+0x20,change==1?0:node);
  if(change==3)put<uint16_t>(p+0x10,1);
  iq4_stock_jpeg_gallery_cold_dirty_55(testcat55);drain55();
  assert(!iq4_stock_jpeg_gallery_is_photo_55(testcat55,old));
  if(change<2){
   if(change==1)put<uintptr_t>(p+0x20,node);
   own55("DE000003.JPG",11);
  }else assert(!value55<uint8_t>(p+0xe)&&!invalidations55);
  assert(!getHeld()&&native_count55==3&&enters55==leaves55);++cases;
 }
 // Cold registration survives native cache eviction with no directory event.
 reset55("recycled_without_refresh");assert(iq4_stock_jpeg_gallery_bind_55(testcat55));drain55();
 own55("IMG0002.JPG",11);
 {const uintptr_t p=record_named55("IMG0002.JPG");const uintptr_t old=value55<uintptr_t>(p+0x20);
  const unsigned index=value55<uint32_t>(old+0xd8),scans=enumerations55,reads=probes55;
  const uintptr_t next=node55(index);put<uintptr_t>(p+0x20,next);
  // Model a new native node for the same real catalog record; old is a token.
  assert(!iq4_stock_jpeg_gallery_is_photo_55(testcat55,old));
  assert(iq4_stock_jpeg_gallery_is_photo_55(testcat55,next));
  assert(!iq4_stock_jpeg_gallery_cold_pending_55()&&enumerations55==scans&&probes55==reads);
  own55("IMG0002.JPG",11);
  put<uint8_t>(p+0xe,18);assert(!iq4_stock_jpeg_gallery_is_photo_55(testcat55,next));
  put<uint8_t>(p+0xe,16);put<uint32_t>(next+0xd8,index+1);assert(!iq4_stock_jpeg_gallery_is_photo_55(testcat55,next));
  put<uint32_t>(next+0xd8,index);assert(iq4_stock_jpeg_gallery_is_photo_55(testcat55,next));
 }++cases;

 reset55("maintenance_reset");
 files55[1].clear();for(unsigned i=0;i<9;++i){char name[13];snprintf(name,sizeof name,"J%07u.JPG",i);files55[1].push_back({name});}
 assert(iq4_stock_jpeg_gallery_bind_55(testcat55)==1);
 assert(iq4_stock_jpeg_gallery_cold_drain_55()==3&&cold_work55.count==9&&cold_work55.index==4&&cold_active55==2);
 const unsigned searches=enumerations55,card_enters=enters55;
 worker_safe100=false;assert(!iq4_stock_jpeg_gallery_cold_reset_100(11)&&cold_work55.index==4);
 worker_safe100=true;cold_running55=1;assert(!iq4_stock_jpeg_gallery_cold_reset_100(11)&&cold_work55.index==4);cold_running55=0;
 /* A stock successful format replaces native catalog/media contents. The
  * extension reset drops its copied candidates, not native resources. */
 native_count55=0;put<uint32_t>(testcat55+0x1b8,0);memset((void*)testrecords55,0,32*40);
 files55[1]={{"NEW00001.JPG"}};
 assert(iq4_stock_jpeg_gallery_cold_reset_100(11)==1&&!cold_active55&&cold_work55.count==0);
 assert(enumerations55==searches&&enters55==card_enters&&!lease55&&!search55&&!native_file55);
 for(const auto&e:entries)assert(!(e.state&&e.card==11));
 drain55();assert(native_count55==1&&record_named55("NEW00001.JPG")&&probed_paths55.back().find("NEW00001.JPG")!=std::string::npos);
 assert(enters55==leaves55);++cases;
 reset55("cold_contract_mismatch");
 assert(!iq4_stock_jpeg_gallery_bind_55(testcat55)&&!iq4_stock_jpeg_gallery_cold_pending_55()&&!enters55&&!enumerations55);++cases;
 for(const char*scenario:{"basic","directory_tail_changes","short_directory_buffer","late_directory","missing_directory","open_failed","busy","late_bind","absent_insert","repeat","rebuild","replaced_node","flags_cleared","flags_cleared_unbound_node","native_jpeg","native_prune","native_raw","native_unknown","two_cards","mirror_failover","sd_only","directory_changed","removed","bad_orientation","full","registry_full","tail_owned","tail_raw","empty","batch","wrong_resolver","search_throw","probe_unknown"}){
  reset55(scenario);unsigned char raw_before[80];memcpy(raw_before,(void*)testrecords55,sizeof raw_before);
  if(scenario55=="late_bind"){assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);assert(!iq4_stock_jpeg_gallery_cold_pending_55());}
  if(scenario55=="late_directory")memset((void*)testdir55[1],0,260);
  if(scenario55=="short_directory_buffer"){
   /* A real strlen+1 allocation: beyond its NUL is deliberately unreadable. */
   const uintptr_t compact=allocate55(14);strcpy((char*)compact,"DCIM/100PHASE");
   testdir55[1]=compact;put<uintptr_t>(testcat55+0x7e0,compact);
  }
  if(scenario55=="busy")busy55=1;
  if(scenario55=="missing_directory")directory_exists55=false;
  if(scenario55=="absent_insert")present55[1]=0;
  if(scenario55=="sd_only"){present55[1]=0;present55[0]=1;}
  if(scenario55=="two_cards"||scenario55=="mirror_failover"){present55[0]=1;files55[0].push_back({"SD000004.JPG"});}
  if(scenario55=="full")put<uint32_t>(testcat55+0x1a8,2);
  if(scenario55=="registry_full")for(auto&e:entries){e.catalog=123;e.state=1;}
  if(scenario55=="tail_owned")put<uintptr_t>(testrecords55+80+0x20,node55(2));
  if(scenario55=="tail_raw")put<uint8_t>(testrecords55+80+0xe,2);
  if(scenario55=="empty")files55[1].clear();
  if(scenario55=="native_jpeg"||scenario55=="native_prune"||scenario55=="native_raw"||scenario55=="native_unknown"){
   native_record55(2,"IMG0002.JPG",scenario55=="native_raw"?2:scenario55=="native_unknown"?0:16,scenario55=="native_prune"?0x21:0x20);
   native_count55=3;put<uint32_t>(testcat55+0x1b8,3);
  }
  if(scenario55=="batch"){files55[1].clear();for(unsigned i=0;i<9;++i){char name[13];snprintf(name,sizeof name,"J%07u.JPG",i);files55[1].push_back({name});}}
  if(scenario55=="basic"){
   materialize55(1);struct stat status={};
   const auto wildcard=mounts55[1]+"/"+(char*)testdir55[1]+"/*.*";
   assert(::stat(wildcard.c_str(),&status)!=0);
  }
  assert(iq4_stock_jpeg_gallery_bind_55(testcat55)==1&&iq4_stock_jpeg_only_gallery_bound_55());
  assert(iq4_stock_jpeg_gallery_cold_pending_55()&&!enumerations55&&!probes55&&!enters55);
  if(scenario55=="late_directory"||scenario55=="missing_directory"||scenario55=="busy"||scenario55=="wrong_resolver"||scenario55=="open_failed"){
   assert(iq4_stock_jpeg_gallery_cold_drain_55()==3&&iq4_stock_jpeg_gallery_cold_pending_55()&&!probes55);
   if(scenario55!="open_failed")assert(!enumerations55);
   busy55=0;directory_exists55=true;strcpy((char*)testdir55[1],"DCIM/100PHASE");
   if(scenario55=="open_failed"){
    assert(native_count55==2&&enumerations55==1&&search_closes55==1&&!native_search55&&!lease55);
    scenario55="basic";
   }
   if(scenario55=="wrong_resolver"){assert(native_count55==2);scenario55="basic";}
  }
  if(scenario55=="absent_insert"){
   drain55();assert(native_count55==2&&!enumerations55&&!enters55);present55[1]=1;
   assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55&&iq4_stock_jpeg_gallery_cold_pending_55());
  }
  if(scenario55=="search_throw"||scenario55=="probe_unknown"){
   assert(iq4_stock_jpeg_gallery_cold_drain_55()==-1&&!iq4_stock_jpeg_gallery_cold_pending_55());
   assert(getHeld()&&native_count55==2&&!lease55&&!locks55&&!search55&&!native_file55&&enters55==leaves55&&search_closes55==1);
   assert(!memcmp((void*)testrecords55,raw_before,sizeof raw_before));++cases;continue;
  }
  if(scenario55=="batch"){
   unsigned advanced=0;
   assert(iq4_stock_jpeg_gallery_cold_batch_157(&advanced)==3&&advanced==1&&probes55==4&&native_count55==6&&enumerations55==1&&search_closes55==1&&!lease55);
   drain55();assert(probes55==9&&native_count55==11&&enumerations55==1&&sorts55==3);unchanged_raw55(raw_before);++cases;continue;
  }
  drain55();unchanged_raw55(raw_before);
  if(scenario55=="basic"||scenario55=="sd_only"||scenario55=="two_cards"){
   assert(value55<uint8_t>(record_named55("IMG0001.IIQ")+0xe)==18);
   assert(!entry_named55("IMG0001.JPG")&&!record_named55("IMG0001.JPG"));
   assert(value55<uint8_t>(record_named55("BR0001.IIQ")+0xe)==4);
  }
  assert(!lease55&&!locks55&&!search55&&!native_file55&&enters55==leaves55&&enumerations55==search_closes55);
  if(scenario55=="removed"){
   assert(native_count55==2&&probes55==1);removed55=0;present55[1]=1;scenario55="basic";
   assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);drain55();unchanged_raw55(raw_before);
  }
  if(scenario55=="full"||scenario55=="registry_full"||scenario55=="tail_owned"||scenario55=="tail_raw"||scenario55=="empty"||scenario55=="bad_orientation"||scenario55=="wrong_resolver"){
   assert(native_count55==2&&!sorts55);++cases;continue;
  }
  if(scenario55=="native_prune"||scenario55=="native_raw"||scenario55=="native_unknown"){
   assert(native_count55==4&&!entry_named55("IMG0002.JPG"));own55("DE000003.JPG",11);++cases;continue;
  }
  if(scenario55!="flags_cleared_unbound_node"){
   own55("IMG0002.JPG",scenario55=="sd_only"?10:11);own55("DE000003.JPG",scenario55=="sd_only"?10:11);
  }
  assert(native_count55==(scenario55=="two_cards"||scenario55=="mirror_failover"?5u:4u));
  if(scenario55=="native_jpeg")assert(invalidations55==2);
  if(scenario55=="two_cards"||scenario55=="mirror_failover")own55("SD000004.JPG",10);
  if(scenario55=="mirror_failover"){
   present55[1]=0;memset((void*)testrecords55,0,32*40);memcpy((void*)testrecords55,raw_before,80);
   native_count55=2;put<uint32_t>(testcat55+0x1b8,2);
   assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);drain55();unchanged_raw55(raw_before);
   assert(native_count55==5);own55("IMG0002.JPG",10);own55("DE000003.JPG",10);own55("SD000004.JPG",10);
  }
  if(scenario55=="directory_changed"){
   assert(probed_paths55.front().find("DCIM/100PHASE/")!=std::string::npos);
   assert(strstr(entry_named55("IMG0002.JPG")->path,"DCIM/101PHASE/"));
  }
  if(scenario55=="repeat"||scenario55=="rebuild"||scenario55=="replaced_node"||scenario55=="flags_cleared"||scenario55=="flags_cleared_unbound_node"){
   if(scenario55=="rebuild"){
    /* Native rebuilt records have new node tokens; old registry is stale. */
    memset((void*)testrecords55,0,32*40);memcpy((void*)testrecords55,raw_before,80);
    native_count55=2;put<uint32_t>(testcat55+0x1b8,2);
   }
   if(scenario55=="replaced_node"){
    const uintptr_t p=record_named55("IMG0002.JPG");const uint32_t index=value55<uint32_t>(value55<uintptr_t>(p+0x20)+0xd8);
    put<uintptr_t>(p+0x20,node55(index));
   }
   if(scenario55=="flags_cleared"||scenario55=="flags_cleared_unbound_node"){
    for(unsigned i=0;i<native_count55;++i){const uintptr_t p=testrecords55+40*i;put<uint8_t>(p+0xe,(uint8_t)(value55<uint8_t>(p+0xe)&~16u));}
    assert(!iq4_stock_jpeg_gallery_cold_pending_55());iq4_stock_jpeg_gallery_cold_dirty_55(testcat55);
    assert(iq4_stock_jpeg_gallery_cold_pending_55());
   }else assert(iq4_stock_jpeg_gallery_card_refresh_55(testcat55)==0x55);
   drain55();unchanged_raw55(raw_before);
   assert(native_count55==4);own55("IMG0002.JPG",11);own55("DE000003.JPG",11);
   if(scenario55=="replaced_node")assert(invalidations55==2);
  }
  const unsigned old_probes=probes55;assert(iq4_stock_jpeg_gallery_cold_drain_55()==0&&probes55==old_probes);
  ++cases;
 }
 for(auto r:memory55)free((void*)r.p);
 for(const auto&mount:mounts55)std::filesystem::remove_all(mount);
 printf("PASS %u cold gallery scenarios; real temporary directory stat/opendir/readdir rejects literal wildcard, production bind/refresh/idle drain, bounded batches, RAW/Black Ref untouched, scoped native/card/codec fixtures\n",cases);
}
