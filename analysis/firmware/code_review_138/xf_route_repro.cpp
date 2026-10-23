#define main prior_fixture_main
#include "tools/firmware/antiflicker_status_137/test_runtime.cpp"
#undef main
int main(){
 for(unsigned type=0;type<4;++type){
  const Values v{50,1,0,type,1,50};
  unsigned state=selected_state(v);
  printf("{\"camera_type\":%u,\"native_is_xf\":%s,\"extension_blue\":%s,\"frequency\":%u}\n",type,type==0?"true":"false",state&0x200?"true":"false",state&255);
 }
}
