/* An unconfirmed first edit must not become the base of a different edit.
 * This exercises the real stores in isolated directories, with each scenario
 * invoked as a fresh host process. */
#include "grain.h"
#include "settings.h"
#include "../halation_142/glow.h"
#include "../halation_142/settings.h"
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <unistd.h>
extern "C" {
const char *iq4_grain_store_test_143_root;
int iq4_grain_store_test_143_ubifs=1;
}
static unsigned read_failures157,sync_count157,fail_sync157;
extern "C" int iq4_grain_store_test_143_fault(unsigned op){
 if(op==4&&read_failures157){--read_failures157;return EIO;}
 if(op==6&&++sync_count157==fail_sync157)return EIO;
 return 0;
}
int main(int argc,char**argv){
 assert(argc==4);const bool grain=!strcmp(argv[1],"grain");
 const bool reopen=!strcmp(argv[2],"menu");
 const unsigned at=(unsigned)atoi(argv[3]);assert(at==3||at==4);
 char root[]="/tmp/iq4-effects-XXXXXX";assert(mkdtemp(root));
 iq4_grain_store_test_143_root=root;
 auto save=grain?iq4_grain_store_save_143:iq4_glow_store_save_151;
 auto load=grain?iq4_grain_store_load_143:iq4_glow_store_load_151;
 auto restore=grain?iq4_grain_restore_143:iq4_glow_restore_151;
 auto get=grain?iq4_grain_settings_143:iq4_glow_settings_142;
 auto edit=grain?iq4_grain_set_143:iq4_glow_set_142;
 const unsigned off=grain?0u:0x50u;
 assert(!save(off));
 read_failures157=2;restore();restore();
 assert(!read_failures157&&get()==off);
 sync_count157=0;fail_sync157=at;
 assert(!edit(0,1)&&sync_count157>=at&&get()==off);
 fail_sync157=0;
 if(reopen){restore();assert(get()==off);}
 assert(edit(1,1)&&get()==(off|4u));
 assert(!iq4_glow_capture_142()&&!iq4_grain_capture_143(1));
 unsigned saved=0;assert(!load(&saved)&&saved==(off|4u));
 assert(edit(0,1)&&get()==(off|5u));
 assert(!load(&saved)&&saved==(off|5u));
 std::filesystem::remove_all(root);
 printf("PASS %s %s: fsync %u rejection, independent field merge and explicit retry\n",argv[1],argv[2],at);
}
