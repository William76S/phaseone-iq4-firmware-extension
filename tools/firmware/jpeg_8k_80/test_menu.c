#include "../localization_70/localization.h"
#include "../stock_storage_router_55/status.h"
#include "render.h"
#include "../jpeg_crop_112/settings.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void *iq4_stock_jpeg_size_child_02(void *,void *,uintptr_t);
static unsigned char *stock;
static size_t stock_bytes;
static uint64_t parent[0x200/8],original[0x80/8],dto[0x80/8],queue[0x200/8],manager[0x800/8];
static struct Region {uintptr_t base;size_t bytes;} regions[48];
static unsigned region_count,allocations,child_count,chinese,get_unavailable,set_rejected,set_calls;
static uint32_t choice,stage=100;
static void *children[4],*submenu;
static unsigned tether_state;
static void *crop_page,*crop_children[IQ4_JPEG_CROP_CHOICES112];
static unsigned crop_children_count,crop_choice,crop_get_unavailable,crop_set_rejected,crop_set_calls;
uint32_t iq4_tether_status_97(void){return tether_state;}
static uintptr_t current_queue;
static void put(void *p,size_t offset,uintptr_t value){memcpy((char *)p+offset,&value,8);}
static void region(void *p,size_t n){assert(region_count<48);regions[region_count++]=(struct Region){(uintptr_t)p,n};}
int iq4_native_self_read_01(void *unused,uintptr_t p,void *out,size_t n){
    (void)unused;
    if(p>=0x400000&&n<=stock_bytes&&p-0x400000<=stock_bytes-n){memcpy(out,stock+p-0x400000,n);return 1;}
    for(unsigned i=0;i<region_count;++i){struct Region r=regions[i];
        if(p>=r.base&&n<=r.bytes&&p-r.base<=r.bytes-n){memcpy(out,(void *)p,n);return 1;}
    }
    return 0;
}
uint32_t iq4_extensions_installation_stage_02(void){return stage;}
int iq4_f4_native_current_02(uintptr_t *out){*out=current_queue;return 1;}
int iq4_stock_jpeg_extended_size_get_02(uint32_t *out){if(get_unavailable)return 0;*out=choice;return 1;}
int iq4_stock_jpeg_extended_size_set_02(uint32_t value){
    ++set_calls;assert(value==0||value==2);if(set_rejected)return 0;choice=value;return 1;
}
int iq4_jpeg_crop_get_112(uint32_t *out){if(crop_get_unavailable)return 0;*out=crop_choice;return 1;}
int iq4_jpeg_crop_set_112(uint32_t value){
    ++crop_set_calls;assert(value<IQ4_JPEG_CROP_CHOICES112);
    if(crop_set_rejected)return 0;crop_choice=value;return 1;
}
int iq4_f4_menu_new_03(size_t bytes,void **out){
    *out=calloc(1,bytes);assert(*out);region(*out,bytes);++allocations;return 1;
}
int iq4_f4_menu_ctor_03(uintptr_t ctor,void *p){assert(p&&(ctor==0x4e5744||ctor==0x4e9d30));return 1;}
int iq4_f4_menu_append_03(void *menu,void *child){
    if(!submenu)submenu=menu;
    uint32_t title;memcpy(&title,(char*)menu+0x14,4);
    if(submenu==menu){assert(child_count<4);children[child_count++]=child;}
    else if(title==IQ4_L10N_JPEG_CROP112){
        if(!crop_page)crop_page=menu;assert(crop_page==menu&&crop_children_count<IQ4_JPEG_CROP_CHOICES112);
        crop_children[crop_children_count++]=child;
    }else assert(0);
    return 1;
}
int iq4_l10n_host_chinese_70(void){return chinese;}
typedef char *(*Text)(void *,char *,int32_t);
typedef uint32_t (*Activate)(void *);
static uintptr_t *table(void *object){uintptr_t *v;memcpy(&v,object,sizeof v);return v;}
static void label(void *object,unsigned slot,const char *expected){
    char text[160];assert(((Text)table(object)[slot])(object,text,sizeof text)==text);assert(!strcmp(text,expected));
}
static uint32_t activate(void *object){return ((Activate)table(object)[10])(object);}
int main(int argc,char **argv){
    assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(!fseek(f,0,SEEK_END));long n=ftell(f);assert(n==11874544);
    stock_bytes=(size_t)n;stock=malloc(stock_bytes);assert(stock);rewind(f);assert(fread(stock,1,stock_bytes,f)==stock_bytes);assert(!fclose(f));
    region(parent,sizeof parent);region(original,sizeof original);region(dto,sizeof dto);region(queue,sizeof queue);region(manager,sizeof manager);
    put(parent,0,0xb8f9b8);uint32_t title=389;memcpy((char *)parent+0x14,&title,4);
    put(original,0,0xb8fd40);put(original,0x18,(uintptr_t)dto);put(dto,0,0xbbf3f8);
    put(queue,0,0xb91f48);put(queue,0x1c8,(uintptr_t)manager);put(manager,0,0xb8f358);put(manager,8,(uintptr_t)queue);current_queue=(uintptr_t)queue;
    assert(iq4_stock_jpeg_size_child_02(parent,original,0x4f0528)==original&&!allocations);
    stage=99;assert(iq4_stock_jpeg_size_child_02(parent,original,0x4f052c)==original&&!allocations);stage=100;
    stock[0x4f04f4-0x400000]^=1;assert(iq4_stock_jpeg_size_child_02(parent,original,0x4f052c)==original&&!allocations);stock[0x4f04f4-0x400000]^=1;
    void *menu=iq4_stock_jpeg_size_child_02(parent,original,0x4f052c);
    assert(menu!=original&&menu==submenu&&allocations==15&&child_count==4);
    assert(iq4_stock_jpeg_size_child_02(parent,original,0x4f052c)==menu&&allocations==15);
    assert(crop_page&&children[3]==crop_page&&crop_children_count==10);
    memcpy(&title,(char *)menu+0x14,4);assert(title==IQ4_L10N_JPEG_SIZE70);
    label(menu,3,"JPEG Size");label(menu,4,"4K");
    label(children[0],3,"4K");label(children[1],3,"24MP");
    label(children[2],3,"Tether Transfer");label(children[2],4,"No transfer yet");
    tether_state=4;label(children[2],4,"Host received");
    chinese=1;label(children[2],3,"联机传输");label(children[2],4,"电脑已接收");
    tether_state=5;label(children[2],4,"联机传输失败");chinese=0;
    assert(!activate(children[2]));
    assert(!set_calls);
    label(children[0],4,"Selected");label(children[1],4,"");
    set_rejected=1;assert(!activate(children[1])&&choice==0&&set_calls==1);
    label(children[1],4,"");label(children[0],4,"Selected");set_rejected=0;
    /* Menuindex1 maps to persistedchoice2, never the removedchoice1. */
    assert(activate(children[1])==1&&choice==2&&set_calls==2);
    label(menu,4,"24MP");label(children[0],4,"");label(children[1],4,"Selected");
    chinese=1;label(children[1],3,"2400万像素");label(menu,4,"2400万像素");
    label(children[1],4,"已选择");chinese=0;
    unsigned old_calls=set_calls;current_queue=0;
    assert(!activate(children[0])&&set_calls==old_calls&&choice==2);current_queue=(uintptr_t)queue;
    assert(!activate(children[2])&&set_calls==old_calls);
    get_unavailable=1;label(menu,4,"");label(children[0],4,"");label(children[1],4,"");get_unavailable=0;
    for(unsigned invalid=1;invalid<=3;invalid+=2){choice=invalid;
        label(menu,4,"");label(children[0],4,"");label(children[1],4,"");}
    choice=2;
    static const char *crop_names[]={"Off","XPan 65:24","16:9","3:2","1:1","5:4","7:6","21:9","17:6","Follow Ratio Mask"};
    static const char *crop_zh[]={"关闭","XPan 65:24","16:9","3:2","1:1","5:4","7:6","21:9","17:6","跟随比例遮罩"};
    assert(sizeof crop_names/sizeof *crop_names==IQ4_JPEG_CROP_CHOICES112);
    assert(sizeof crop_zh/sizeof *crop_zh==IQ4_JPEG_CROP_CHOICES112);
    for(chinese=0;chinese<2;++chinese){
        label(crop_page,3,chinese?"JPEG裁切":"JPEG Crop");
        memcpy(&title,(char*)crop_page+0x14,4);assert(title==1270&&title==IQ4_L10N_JPEG_CROP112);
        assert(!strcmp(iq4_l10n_title_text_70(NULL,title),chinese?"JPEG裁切":"JPEG Crop"));
        for(unsigned selected=0;selected<IQ4_JPEG_CROP_CHOICES112;++selected){
            const unsigned before_size=set_calls,old_size=choice;
            assert(activate(crop_children[selected])&&crop_choice==selected);
            assert(set_calls==before_size&&choice==old_size);
            label(crop_page,4,chinese?crop_zh[selected]:crop_names[selected]);
            for(unsigned row=0;row<IQ4_JPEG_CROP_CHOICES112;++row){
                label(crop_children[row],3,chinese?crop_zh[row]:crop_names[row]);
                label(crop_children[row],4,row==selected?(chinese?"已选择":"Selected"):"");
            }
        }
    }
    chinese=0;crop_choice=1;crop_set_rejected=1;
    assert(!activate(crop_children[3])&&crop_choice==1);label(crop_children[1],4,"Selected");
    label(crop_children[3],4,"");
    assert(!activate(crop_children[9])&&crop_choice==1);
    label(crop_children[9],4,"");label(crop_children[1],4,"Selected");crop_set_rejected=0;
    unsigned prior_crop_calls=crop_set_calls;current_queue=0;
    assert(!activate(crop_children[3])&&crop_set_calls==prior_crop_calls&&crop_choice==1);current_queue=(uintptr_t)queue;
    crop_get_unavailable=1;label(crop_page,4,"Unavailable");
    for(unsigned row=0;row<IQ4_JPEG_CROP_CHOICES112;++row)label(crop_children[row],4,"");crop_get_unavailable=0;
    for(unsigned invalid=10;invalid<=11;++invalid){crop_choice=invalid;label(crop_page,4,"Unavailable");
        for(unsigned row=0;row<IQ4_JPEG_CROP_CHOICES112;++row)label(crop_children[row],4,"");}
    crop_choice=9;choice=0;assert(activate(children[1])&&choice==2&&crop_choice==9);
    for(unsigned i=5;i<region_count;++i)free((void *)regions[i].base);free(stock);
    puts("PASS JPEG menu: 4K/24MP, bilingual crop/Follow and tether; removed timing/quality/status rows; busy/wrong-thread rejection");return 0;
}
