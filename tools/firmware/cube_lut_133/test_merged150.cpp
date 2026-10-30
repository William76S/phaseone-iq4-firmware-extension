#include "lut.h"
#include "test_support.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <string>
#include <filesystem>
#include <unistd.h>
static std::string cards[2],cache_root;
static unsigned held,enters,leaves;static unsigned present[2]={1,1};
extern "C" const char*iq4_lut_test_root_133(unsigned c){assert(c==10||c==11);return cards[c-10].c_str();}
extern "C" const char*iq4_lut_test_cache_root_139(){return cache_root.c_str();}
extern "C" int iq4_lut_test_fault_139(unsigned){return 0;}
extern "C" int iq4_stock_jpeg_gallery_card_enter_55(unsigned c){assert(!held);if(!present[c-10])return 0;held=c;++enters;return 1;}
extern "C" int iq4_stock_jpeg_gallery_card_guard_55(unsigned c){return held==c&&present[c-10];}
extern "C" int iq4_stock_jpeg_gallery_card_leave_55(unsigned c){assert(held==c);held=0;++leaves;return 1;}
static void scan(){assert(iq4_lut_library_refresh_139());assert(iq4_lut_import_drain_133()==1&&!held&&enters==leaves);}
static void write(unsigned c,const char*name,const char*data){std::ofstream f(cards[c]+"/LUT/"+name);f<<data;assert(f.good());}
static uint64_t row(unsigned i,const char*name){char value[128];uint64_t token=iq4_lut_library_item_139(0,i,value,sizeof value);assert(token&&!strcmp(name,value));return token;}
static void select(uint64_t token,const char*title){assert(iq4_lut_library_select_item_139(0,token)&&iq4_lut_import_drain_133()==1);char value[65];iq4_lut_title_133(value,sizeof value);assert(!strcmp(title,value));}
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
 select(c,"Invert");
 present[1]=0;scan();assert(iq4_lut_library_count_139(0)==3);assert(!iq4_lut_library_select_item_139(0,a));
 select(row(0,"Amber.cube"),"Identity");row(1,"case.cube");row(2,"SD.cube");
 present[0]=0;scan();assert(!iq4_lut_library_count_139(0));
 present[1]=1;scan();assert(iq4_lut_library_count_139(0)==3);select(row(0,"Amber.cube"),"Invert");
 // Changed-file identity is still checked after selecting a merged row.
 auto changed=row(0,"Amber.cube");write(1,"Amber.cube",lut_identity133);
 assert(iq4_lut_library_select_item_139(0,changed)&&iq4_lut_import_drain_133()==1&&iq4_lut_status_133()==IQ4_LUT_FILE133);
 for(unsigned c=0;c<2;++c){std::filesystem::remove_all(cards[c]+"/LUT");std::filesystem::create_directories(cards[c]+"/LUT");present[c]=1;
  for(unsigned i=0;i<32;++i){char name[32];snprintf(name,sizeof name,"%s%02u.cube",c?"XQD":"SD",i);write(c,name,lut_identity133);}}
 scan();assert(iq4_lut_library_count_139(0)==64);row(0,"SD00.cube");row(63,"XQD31.cube");
 assert(!held&&enters==leaves);std::filesystem::remove_all(base);
 puts("PASS merged LUT library: unique 64-row union, XQD precedence, ASCII-case duplicate, SD/XQD only, absent cards, changed file and stale token refusal; native card ports mocked");
}
