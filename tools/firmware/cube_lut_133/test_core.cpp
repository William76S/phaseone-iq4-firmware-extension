#include "lut.h"
#include "test_support.h"
#include <cassert>
#include <cstring>
#include <string>
#include <sstream>
#include <vector>
#include <thread>
#include <atomic>
#include <cstdio>
static uint64_t install(const char*s){unsigned err=99;auto*m=iq4_cube_parse_133(s,strlen(s),&err);assert(m&&!err);assert(iq4_lut_install_133(m));return iq4_lut_capture_133();}
static void bad(const std::string&s){unsigned err=0;auto*m=iq4_cube_parse_133(s.data(),s.size(),&err);assert(!m&&err);}
static int cancel_count;static int guard(){return ++cancel_count<3;}
static void narrow_input157(){
  // Adjacent binary32 numbers on either side of the input 128/255.
  constexpr double lo=0.50196075439453125, hi=0.501960813999176025390625;
  static_assert(double(float(lo))==lo && double(float(hi))==hi);
  std::string text=std::string("LUT_3D_INPUT_RANGE 0.50196075439453125 0.501960813999176025390625\n")+lut_identity133;
  unsigned err=3;
  auto*base=iq4_cube_parse_133(text.data(),text.size(),&err);
  assert(base&&!err);
  size_t bytes=0;
  void*blob=iq4_cube_encode_139(base,&bytes);
  assert(blob&&bytes==212);
  auto*reload=iq4_cube_decode_139(blob,bytes);
  assert(reload);
  free(blob);
  for(auto*model:{base,reload}){
    uint64_t token=iq4_lut_reserve_139(model);assert(token&&iq4_lut_commit_139(token,3,100));
    auto photo=iq4_lut_capture_133(),live=iq4_lut_display_133();
    assert(photo&&live);
    uint8_t src[]={127,128,129},rgb[3]={};
    std::vector<uint8_t> lcd(800*480*4,23);memcpy(lcd.data()+1,src,3);
    assert(iq4_lut_rgb_133(photo,src,rgb,1,1,nullptr));
    assert(iq4_lut_lcd_133(live,lcd.data(),0,0,1,1));
    const uint8_t expected[]={0,128,255};
    assert(!memcmp(expected,rgb,3)&&!memcmp(expected,lcd.data()+1,3)&&lcd[0]==23);
    iq4_lut_release_133(photo);iq4_lut_release_133(live);
  }
}

int main(){
 for(const char*limit:{"1000000","1e6","1000000.000000000000000000","00010.000e5"}){
  std::string file=std::string("LUT_3D_INPUT_RANGE -")+limit+" "+limit+"\n"+lut_identity133;
  unsigned error=0;auto*model=iq4_cube_parse_133(file.data(),file.size(),&error);
  assert(model&&!error);iq4_cube_free_133(model);
 }
 for(const char*above:{"1000000.000000000001","10000001e-1","1.000000000000000001e6","1e7"}){
  bad(std::string("LUT_3D_INPUT_RANGE 0 ")+above+"\n"+lut_identity133);
  bad(std::string("LUT_3D_INPUT_RANGE -")+above+" 1\n"+lut_identity133);
 }
 assert(!iq4_lut_capture_133()&&!iq4_lut_display_133()&&!iq4_lut_set_mode_133(3));
 narrow_input157();
 uint64_t inverse=install(lut_invert133);uint8_t in[3]={12,87,203},out[3]={};
 assert(iq4_lut_rgb_133(inverse,in,out,1,1,nullptr));for(unsigned i=0;i<3;++i)assert(out[i]==255-in[i]);
 assert(iq4_lut_set_strength_133(25));uint64_t quarter=iq4_lut_capture_133();
 assert(quarter!=inverse);uint64_t identity=install(lut_identity133);
 assert(iq4_lut_rgb_133(inverse,in,out,1,1,nullptr)&&out[0]==243);
 assert(iq4_lut_rgb_133(identity,in,out,1,1,nullptr)&&!memcmp(in,out,3));
 assert(iq4_lut_rgb_133(quarter,in,out,1,1,nullptr)&&out[0]==70);
 iq4_lut_release_133(quarter);iq4_lut_release_133(inverse);assert(!iq4_lut_retain_133(inverse));
 iq4_lut_release_133(identity);
 std::string unicode=lut_identity133;unicode.replace(unicode.find("Identity"),8,"中文胶片");
 auto named=install(unicode.c_str());char title[65];iq4_lut_title_133(title,sizeof title);assert(!strcmp(title,"中文胶片"));iq4_lut_release_133(named);
 assert(iq4_lut_set_strength_133(0)&&!iq4_lut_capture_133()&&!iq4_lut_display_133());
 std::string range="LUT_3D_INPUT_RANGE 0 2\n";range+=lut_identity133;auto ranged=install(range.c_str());
 uint8_t full[3]={255,255,255};assert(iq4_lut_rgb_133(ranged,full,out,1,1,nullptr));for(auto v:out)assert(v==128);iq4_lut_release_133(ranged);
 bad(std::string("LUT_3D_INPUT_RANGE 0 1\nDOMAIN_MIN 0 0 0\n")+lut_identity133);
 for(unsigned n:{2u,17u,33u,65u}){
  std::ostringstream cube;cube<<"# RGB order\nLUT_3D_SIZE "<<n<<"\n";
  for(unsigned b=0;b<n;++b)for(unsigned g=0;g<n;++g)for(unsigned r=0;r<n;++r)cube<<(double)r/(n-1)<<' '<<(double)g/(n-1)<<' '<<(double)b/(n-1)<<'\n';
  std::string text=cube.str();unsigned error=0;
  auto*parsed=iq4_cube_parse_133(text.data(),text.size(),&error);assert(parsed&&!error);
  size_t stored_n=0;void*stored=iq4_cube_encode_139(parsed,&stored_n);assert(stored&&stored_n==116+(size_t)n*n*n*12);
  auto*restored=iq4_cube_decode_139(stored,stored_n);assert(restored);size_t second_n=0;
  void*second=iq4_cube_encode_139(restored,&second_n);assert(second&&second_n==stored_n&&!memcmp(stored,second,stored_n));
  ((unsigned char*)stored)[stored_n-1]^=1;assert(!iq4_cube_decode_139(stored,stored_n));
  free(stored);free(second);iq4_cube_free_133(parsed);
  uint64_t reserved=iq4_lut_reserve_139(restored);assert(reserved&&iq4_lut_commit_139(reserved,3,100));uint64_t key=iq4_lut_capture_133();assert(key);
  // The committed key owns the selection reference; retain the test lease.
  for(unsigned x=0;x<256;++x){uint8_t p[3]={(uint8_t)x,(uint8_t)(255-x),(uint8_t)(x*59)},q[3];assert(iq4_lut_rgb_133(key,p,q,1,1,nullptr));assert(!memcmp(p,q,3));}
  iq4_lut_release_133(key);
 }
 bad("");bad("LUT_1D_SIZE 2\n0 0 0\n1 1 1\n");bad("LUT_3D_SIZE 66\n");
 bad("LUT_3D_SIZE 2\nNaN 0 0\n");bad("LUT_3D_SIZE 2\n1e100 0 0\n");bad("LUT_3D_SIZE 2\n1 0 0\n");
 bad(std::string(lut_identity133)+"0 0 0\n");bad(std::string("DOMAIN_MIN 1 0 0\n")+lut_identity133);
 bad(std::string("LUT_3D_SIZE 2\n")+lut_identity133);bad(std::string(4097,'#')+"\n"+lut_identity133);
 std::string nul=lut_identity133;nul[2]=0;bad(nul);
 inverse=install(lut_invert133);
 std::vector<uint8_t> lcd(800*480*4,23),before=lcd;
 assert(iq4_lut_lcd_133(inverse,lcd.data(),12,15,31,29));
 for(int y=0;y<480;++y)for(int x=0;x<800;++x)for(int c=0;c<4;++c){size_t k=4*(y*800+x)+c;assert(lcd[k]==(x>=12&&x<43&&y>=15&&y<44&&c?232:23));}
 assert(!iq4_lut_lcd_133(inverse,lcd.data(),799,0,2,480));
 uint8_t rows[65*9]={},dest[65*9]={};cancel_count=0;assert(!iq4_lut_rgb_133(inverse,rows,dest,3,65,guard));
 for(unsigned i=0;i<64*9;++i)assert(dest[i]==255);for(unsigned i=64*9;i<65*9;++i)assert(!dest[i]);
 iq4_lut_release_133(inverse);
 std::atomic<bool> finished{false};std::thread reader([&]{while(!finished){uint64_t k=iq4_lut_capture_133();if(k){uint8_t dst[3];assert(iq4_lut_rgb_133(k,in,dst,1,1,nullptr));iq4_lut_release_133(k);}}});
 for(unsigned i=0;i<100;++i){uint64_t k=install(i&1?lut_identity133:lut_invert133);iq4_lut_set_mode_133(i%4);iq4_lut_release_133(k);}
 finished=true;reader.join();iq4_lut_set_mode_133(0);
 puts("PASS CUBE: 2/17/33/65 RGB axes, errors, frozen strengths and generations, reference release, concurrent replacement, LCD alpha/bounds and cancellation");
}
