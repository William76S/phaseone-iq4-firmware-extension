#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
#include <errno.h>
#include "../double_exposure_74/config.h"
#define IQ4_DE_SETTINGS_HOST75
#include "../localization_70/de_settings.c"
extern void iq4_de_test_reset74(void);
extern void de_storage_ready157(int);
uintptr_t settings_test_word(uintptr_t va){return va;}
int settings_test_pins(void){return 1;}
int settings_test_new(size_t n,void**p){return !!(*p=calloc(1,n));}
int settings_test_ctor(uintptr_t v,void*p){return v&&p;}
int settings_test_append(void*a,void*b){return a&&b;}
void settings_test_notify(void*p){assert(p);}
int iq4_l10n_host_chinese_70(void){return 0;}
void iq4_capacity_ui_refresh_70(void){}
void iq4_de_ui_refresh_on_ui_74(void){}
const char *iq4_de_config_test_root=".";
int iq4_de_config_test_ubifs=1;
static int read_error, sync_error, sync_count;
int iq4_de_config_test_fault(unsigned op){
    if(op==4 && read_error){--read_error;return EIO;}
    if(op==6 && ++sync_count==sync_error)return EIO;
    return 0;
}
static const char *file="iq4-double-exposure.cfg",*bak="iq4-double-exposure.cfg.bak";
int main(void){
    char tmp[]="/tmp/iq4-de-settings-XXXXXX";assert(mkdtemp(tmp));assert(!chdir(tmp));
    Iq4DeConfig74 c;
    assert(iq4_de_config_load_74(&c)==IQ4_DE_CONFIG_ABSENT74&&c.flags==6&&c.opacity==50);
    uint32_t v1[6]={0};memcpy(v1,"IQ4DEXP4",8);v1[2]=1;v1[3]=7;v1[4]=75;
    uint32_t h=2166136261u;for(int i=0;i<20;++i)h=(h^((unsigned char*)v1)[i])*16777619u;v1[5]=h;
    FILE *fp=fopen(file,"wb");assert(fp&&fwrite(v1,1,24,fp)==24&&!fclose(fp));
    assert(iq4_de_config_load_74(&c)==0&&c.flags==7&&c.opacity==75&&c.revision==1);
    assert(iq4_de_config_save_74(&c)==0);
    uint32_t prev[7];fp=fopen(bak,"rb");assert(fp&&fread(prev,1,28,fp)==24&&!memcmp(prev,v1,24)&&!fclose(fp));
    fp=fopen(file,"rb");assert(fp&&fread(prev,1,28,fp)==28&&prev[2]==2&&!fclose(fp));
    assert(iq4_de_config_load_74(&c)==0&&c.flags==7&&c.opacity==75);
    sync_count=0;sync_error=1;assert(iq4_de_config_save_74(&c)==IQ4_DE_CONFIG_IO74&&sync_count==1);
    assert(iq4_de_config_save_74(&c)==0&&sync_count==2);
    puts("v1 migration, backup bytes, v2 readback and same-value fsync retry passed");
    char sa[32],op[32];assert(iq4_de_settings_root_on_ui_74());
    assert(iq4_de_prepare_settings_on_ui_157());
    item_value(items[SAVE],sa,32);menu_value(opacity_menu,op,32);
    printf("cold first hold: disk On 75%%, shown %s %s\n",sa,op);
    assert(!strcmp(sa,"On")&&!strcmp(op,"75%"));
    assert(iq4_de_toggle_on_ui_74());item_value(items[SAVE],sa,32);menu_value(opacity_menu,op,32);
    printf("after toggle: shown %s %s\n",sa,op);
    assert(!strcmp(sa,"On")&&!strcmp(op,"75%"));
    iq4_de_test_reset74();
    item_value(items[SAVE],sa,32);menu_value(opacity_menu,op,32);
    assert(!strcmp(sa,"Unavailable")&&!strcmp(op,"Unavailable"));
    /* A bad initial read must never write defaults over persisted flags.
     * Draw calls neither access the file nor present an unverified choice. */
    read_error=2;
    assert(!iq4_de_prepare_settings_on_ui_157()&&read_error==1);
    item_value(items[SAVE],sa,32);menu_value(opacity_menu,op,32);
    assert(!strcmp(sa,"Unavailable")&&!strcmp(op,"Unavailable")&&read_error==1);
    activate(opacity_items[3]);assert(!read_error);
    assert(iq4_de_config_load_74(&c)==0&&c.flags==7&&c.opacity==75);
    activate(opacity_items[3]);
    assert(iq4_de_config_load_74(&c)==0&&c.flags==7&&c.opacity==25);
    iq4_de_test_reset74();read_error=1;
    assert(!iq4_de_setting_on_ui_74(IQ4_DE_OPACITY74,50));
    assert(iq4_de_config_load_74(&c)==0&&c.flags==7&&c.opacity==25);
    activate(items[SAVE]);
    assert(iq4_de_config_load_74(&c)==0&&c.flags==7&&c.opacity==25);
    de_storage_ready157(0);
    assert(!strcmp(item_value(items[SAVE],sa,32),"On (requires JPEG or Both)"));
    de_storage_ready157(-1);
    assert(!strcmp(item_value(items[SAVE],sa,32),"On (storage unavailable)"));
    activate(items[SAVE]);
    assert(!strcmp(item_value(items[SAVE],sa,32),"Storage Unavailable"));
    de_storage_ready157(0);
    assert(!strcmp(item_value(items[SAVE],sa,32),"Requires JPEG or Both"));
    de_storage_ready157(1);
    assert(iq4_de_config_load_74(&c)==0&&c.flags==6&&c.opacity==25);
    puts("PASS cold popup, failed read, opacity and save preserve independent persisted choices");
    for(unsigned cold=0;cold<2;++cold){
        assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));
        if(cold)iq4_de_test_reset74();
        iq4_de_iiq_selected_on_ui_157();
        assert(iq4_de_config_load_74(&c)==0&&c.flags==6&&c.opacity==25);
        iq4_de_test_reset74();assert(iq4_de_prepare_settings_on_ui_157());
        assert(!strcmp(item_value(items[SAVE],sa,32),"Off"));
    }
    sync_count=0;sync_error=4;
    assert(!iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));
    assert(!strcmp(item_value(items[STATUS],sa,32),"Save unconfirmed"));
    assert(iq4_de_toggle_on_ui_74());
    assert(!strcmp(item_value(items[STATUS],sa,32),"Save unconfirmed"));
    sync_error=0;assert(iq4_de_setting_on_ui_74(IQ4_DE_SAVE74,1));
    assert(!strcmp(item_value(items[SAVE],sa,32),"On"));
    assert(!unlink(file)&&!unlink(bak)&&!chdir("/")&&!rmdir(tmp));
}
