#define _GNU_SOURCE
#include "config.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
const char *iq4_de_config_test_root;
int iq4_de_config_test_ubifs=1;
static unsigned fault_op;
int iq4_de_config_test_fault(unsigned op){return op==fault_op?5:0;}
int main(void){char root[]="/tmp/iq4-double-config74-XXXXXX";assert(mkdtemp(root));iq4_de_config_test_root=root;
 Iq4DeConfig74 c={};assert(iq4_de_config_load_74(&c)==IQ4_DE_CONFIG_ABSENT74&&c.flags==6&&c.opacity==50);
 unsigned count=0;for(unsigned f=0;f<8;++f)for(unsigned a=0;a<=100;a+=10){
  Iq4DeConfig74 v={f,a,1};assert(iq4_de_config_save_74(&v)==IQ4_DE_CONFIG_OK74);
  assert(iq4_de_config_load_74(&c)==IQ4_DE_CONFIG_OK74&&!memcmp(&c,&v,sizeof c));++count;}
 Iq4DeConfig74 bad={8,50,1};assert(iq4_de_config_save_74(&bad)==IQ4_DE_CONFIG_INVALID74);
 bad=(Iq4DeConfig74){6,101,1};assert(iq4_de_config_save_74(&bad)==IQ4_DE_CONFIG_INVALID74);
 bad=(Iq4DeConfig74){6,50,2};assert(iq4_de_config_save_74(&bad)==IQ4_DE_CONFIG_INVALID74);
 Iq4DeConfig74 previous=c,next={6,25,1};fault_op=5;assert(iq4_de_config_save_74(&next)==IQ4_DE_CONFIG_IO74);
 fault_op=0;assert(iq4_de_config_load_74(&c)==IQ4_DE_CONFIG_OK74&&!memcmp(&c,&previous,sizeof c));
 char path[256];snprintf(path,sizeof path,"%s/iq4-double-exposure.cfg",root);
 assert(!unlink(path));assert(!symlink("unrelated-private-config",path));
 assert(iq4_de_config_save_74(&next)==IQ4_DE_CONFIG_INVALID74);assert(!unlink(path));
 snprintf(path,sizeof path,"%s/iq4-double-exposure.cfg.bak",root);assert(!unlink(path));assert(!rmdir(root));
 printf("PASS %u persistent config roundtrips; invalid flags/opacity/revision, write failure rollback, foreign symlink refusal\n",count);
}
