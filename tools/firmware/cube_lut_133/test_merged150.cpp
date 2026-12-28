#include "lut.h"
#include "test_support.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <string>
#include <filesystem>
#include <unistd.h>
#include <cerrno>
static std::string cards[2],cache_root;
static unsigned held,enters,leaves;static unsigned present[2]={1,1};
extern "C" const char*iq4_lut_test_root_133(unsigned c){assert(c==10||c==11);return cards[c-10].c_str();}
extern "C" const char*iq4_lut_test_cache_root_139(){return cache_root.c_str();}
static unsigned fail_scan_op157;
static bool remove_after_scan157;
extern "C" int iq4_lut_test_fault_139(unsigned op){
 if(held==11&&op==5&&remove_after_scan157){remove_after_scan157=false;present[1]=0;}
 if(held==11&&op==fail_scan_op157){fail_scan_op157=0;return EIO;}
 return 0;
}
extern "C" int iq4_stock_jpeg_gallery_card_present_55(unsigned c){return present[c-10];}
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(unsigned c){assert(!held);if(!present[c-10])return 0;held=c;++enters;return 1;}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(unsigned c){return held==c&&present[c-10];}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(unsigned c){assert(held==c);held=0;++leaves;return 1;}
static void scan(){assert(iq4_lut_library_refresh_139());assert(iq4_lut_import_drain_133()==1&&!held&&enters==leaves);}
static void write(unsigned c,const char*name,const char*data){std::ofstream f(cards[c]+"/LUT/"+name);f<<data;assert(f.good());}
static uint64_t row(unsigned i,const char*name){char value[128];uint64_t token=iq4_lut_library_item_139(0,i,value,sizeof value);assert(token&&!strcmp(name,value));return token;}
static void select(uint64_t token,const char*title){
 assert(iq4_lut_library_select_item_139(0,token)&&iq4_lut_import_drain_133()==1);
 assert(iq4_lut_status_133()==IQ4_LUT_READY133&&iq4_lut_library_selected_139(0,(token&255u)-1));
 char value[65];iq4_lut_title_133(value,sizeof value);assert(!strcmp(title,value));
}
int main(){
 char t[]="/tmp/iq4-lut-merged-XXXXXX";char*p=mkdtemp(t);assert(p);std::string base=p;
 cache_root=base+"/cache";std::filesystem::create_directories(cache_root);
 for(unsigned c=0;c<2;++c){cards[c]=base+(c?"/xqd":"/sd");std::filesystem::create_directories(cards[c]+"/LUT");}
 iq4_lut_startup_139();
 write(0,"Amber.cube",lut_identity133);write(1,"Amber.cube",lut_invert133);
 write(0,"SD.cube",lut_identity133);write(1,"XQD.cube",lut_invert133);
 write(0,"case.cube",lut_identity133);write(1,"CASE.CUBE",lut_invert133);
 scan();assert(iq4_lut_library_count_139(0)==4);
 auto a=row(0,"Amber.cube"),c=row(1,"CASE.CUBE");row(2,"SD.cube");row(3,"XQD.cube");
 select(a,"Invert");assert(iq4_lut_library_selected_139(0,0)&&iq4_lut_library_selected_139(11,0)&&!iq4_lut_library_selected_139(10,0));
 // Both rows have the same title. A vanished card must not look like
 // a successful switch merely because that title is still present.
 present[1]=0;
 assert(iq4_lut_library_select_item_139(0,c)&&iq4_lut_import_drain_133()==1);
 assert(iq4_lut_status_133()==IQ4_LUT_CARD133&&iq4_lut_library_selected_139(0,0)&&
        !iq4_lut_library_selected_139(0,1));
 present[1]=1;select(c,"Invert");
 for(unsigned op:{1u,7u,5u}){
  fail_scan_op157=op;scan();
  assert(!fail_scan_op157&&iq4_lut_status_133()==IQ4_LUT_CARD133&&row(0,"Amber.cube")==a);
  select(a,"Invert");
 }
 remove_after_scan157=true;scan();
 assert(!remove_after_scan157&&!present[1]&&iq4_lut_status_133()==IQ4_LUT_CARD133);
 assert(row(0,"Amber.cube")==a);
 present[1]=0;scan();assert(iq4_lut_library_count_139(0)==3);assert(!iq4_lut_library_select_item_139(0,a));
 select(row(0,"Amber.cube"),"Identity");row(1,"case.cube");row(2,"SD.cube");
 present[0]=0;scan();assert(!iq4_lut_library_count_139(0));
 present[1]=1;scan();assert(iq4_lut_library_count_139(0)==3);select(row(0,"Amber.cube"),"Invert");
 // Changed-file identity is still checked after selecting a merged row.
 auto changed=row(0,"Amber.cube");write(1,"Amber.cube",lut_identity133);
 assert(iq4_lut_library_select_item_139(0,changed)&&iq4_lut_import_drain_133()==1&&iq4_lut_status_133()==IQ4_LUT_FILE133);
 scan();
 assert(!iq4_lut_library_selected_139(0,0)&&!iq4_lut_library_selected_139(11,0));
 char source_name[128];iq4_lut_selected_name_139(source_name,sizeof source_name);
 assert(!strcmp(source_name,"Amber.cube"));
 select(row(0,"Amber.cube"),"Identity");
 assert(iq4_lut_library_selected_139(0,0));
 for(unsigned c=0;c<2;++c){std::filesystem::remove_all(cards[c]+"/LUT");std::filesystem::create_directories(cards[c]+"/LUT");present[c]=1;
  for(unsigned i=0;i<32;++i){char name[32];snprintf(name,sizeof name,"%s%02u.cube",c?"XQD":"SD",i);write(c,name,lut_identity133);}}
 scan();assert(iq4_lut_library_count_139(0)==64);row(0,"SD00.cube");row(63,"XQD31.cube");
 // A legacy root duplicate must neither displace a unique name nor win
 // against LUT/ when the two copies straddle the per-card limit.
 std::filesystem::remove_all(cards[1]+"/LUT");std::filesystem::create_directories(cards[1]+"/LUT");
 std::ofstream(cards[1]+"/LUT.cube")<<lut_identity133;
 write(1,"LUT.cube",lut_invert133);
 for(unsigned i=0;i<30;++i){char name[32];snprintf(name,sizeof name,"A%02u.cube",i);write(1,name,lut_identity133);}
 write(1,"Z.cube",lut_identity133);
 scan();assert(iq4_lut_library_count_139(0)==64);row(63,"Z.cube");select(row(30,"LUT.cube"),"Invert");
 std::filesystem::remove(cards[1]+"/LUT/Z.cube");write(1,"A30.cube",lut_identity133);
 scan();assert(iq4_lut_library_count_139(0)==64);select(row(31,"LUT.cube"),"Invert");
 assert(!held&&enters==leaves);std::filesystem::remove_all(base);
 puts("PASS merged LUT library: unique 64-row union, XQD precedence, ASCII-case duplicate, SD/XQD only, absent cards, changed file and stale token refusal; native card ports mocked");
}
