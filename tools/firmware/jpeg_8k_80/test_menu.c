#include "../localization_70/localization.h"
#include "../stock_storage_router_55/status.h"
#include "render.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void *iq4_stock_jpeg_size_child_02(void *,void *,uintptr_t);
static unsigned char *stock;
static size_t stock_bytes;
static uint64_t parent[0x200/8],original[0x80/8],dto[0x80/8],queue[0x200/8],manager[0x800/8];
static struct Region {uintptr_t base;size_t bytes;} regions[10];
static unsigned region_count,allocations,child_count,chinese,get_unavailable,set_rejected,set_calls;
static uint32_t choice,stage=100,last_failure,last_detail;
static void *children[4],*submenu;
static uintptr_t current_queue;
static void put(void *p,size_t offset,uintptr_t value){memcpy((char *)p+offset,&value,8);}
static void region(void *p,size_t n){assert(region_count<10);regions[region_count++]=(struct Region){(uintptr_t)p,n};}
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
    ++set_calls;assert(value<=1);if(set_rejected)return 0;choice=value;return 1;
}
int iq4_stock_jpeg_quality_get_02(uint32_t *out){*out=100;return 1;}
int iq4_stock_jpeg_last_failure_55(uint32_t *out,uint32_t *detail){*out=last_failure;*detail=last_detail;return 1;}
int iq4_f4_menu_new_03(size_t bytes,void **out){
    *out=calloc(1,bytes);assert(*out);region(*out,bytes);++allocations;return 1;
}
int iq4_f4_menu_ctor_03(uintptr_t ctor,void *p){assert(p&&(ctor==0x4e5744||ctor==0x4e9d30));return 1;}
int iq4_f4_menu_append_03(void *menu,void *child){
    if(!submenu)submenu=menu;assert(submenu==menu&&child_count<4);children[child_count++]=child;return 1;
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
    void *menu=iq4_stock_jpeg_size_child_02(parent,original,0x4f052c);assert(menu!=original&&menu==submenu&&allocations==5&&child_count==4);
    assert(iq4_stock_jpeg_size_child_02(parent,original,0x4f052c)==menu&&allocations==5);
    memcpy(&title,(char *)menu+0x14,4);assert(title==IQ4_L10N_JPEG_SIZE70);
    label(menu,3,"JPEG Size");label(menu,4,"4K");
    label(children[0],3,"4K");label(children[1],3,"8K");label(children[2],3,"JPEG Quality");label(children[2],4,"100");label(children[3],4,"Ready");
    label(children[0],4,"Selected");label(children[1],4,"");assert(activate(children[1])==1&&choice==1&&set_calls==1);
    label(menu,4,"8K");label(children[0],4,"");label(children[1],4,"Selected");
    set_rejected=1;assert(!activate(children[0])&&choice==1);label(children[0],4,"");label(children[1],4,"Selected");set_rejected=0;
    unsigned old_calls=set_calls;current_queue=0;assert(!activate(children[0])&&set_calls==old_calls&&choice==1);current_queue=(uintptr_t)queue;
    assert(!activate(children[2])&&!activate(children[3])&&set_calls==old_calls);
    get_unavailable=1;label(menu,4,"");label(children[0],4,"");label(children[1],4,"");get_unavailable=0;
    choice=2;label(menu,4,"");label(children[0],4,"");label(children[1],4,"");choice=1;
    static const uint32_t failures[]={IQ4_JPEG_FAILURE_8K_SOURCE55,IQ4_JPEG_FAILURE_8K_RESOURCE55,IQ4_JPEG_FAILURE_8K_RENDER55};
    static const char *english[]={"8K source unsupported","8K buffer unavailable","8K render failed"};
    static const char *translated[]={"8K原始图像不支持","8K工作内存不足","8K渲染失败"};
    for(unsigned i=0;i<3;++i){last_failure=failures[i];chinese=0;label(children[3],4,english[i]);chinese=1;label(children[3],4,translated[i]);}
    /* The real menu callback consumes one stage/detail snapshot. Only SOURCE
     * interprets the detail; unknown/legacy values retain the general message. */
    static const struct {uint32_t detail;const char *en,*zh;} source_details[]={
        {IQ4_JPEG8K_DETAIL_INTERFACE80,"8K interface mismatch","8K接口不匹配"},
        {IQ4_JPEG8K_DETAIL_SIZE80,"8K source size unsupported","8K原始尺寸不支持"},
        {IQ4_JPEG8K_DETAIL_CACHE80,"8K RAW cache unavailable","8K原始缓存不可用"},
        {IQ4_JPEG8K_DETAIL_ORIENTATION80,"8K orientation unsupported","8K方向不支持"},
        {IQ4_JPEG8K_DETAIL_METADATA80,"8K source metadata mismatch","8K原始信息不匹配"},
        {IQ4_JPEG8K_DETAIL_REQUEST80,"8K render request mismatch","8K渲染请求不匹配"},
        {IQ4_JPEG8K_DETAIL_FILE_SOURCE80,"8K file source unsupported","8K文件来源未接通"},
        {IQ4_JPEG8K_DETAIL_IDENTITY80,"8K photo identity mismatch","8K照片身份不匹配"},
        {0,"8K source unsupported","8K原始图像不支持"},
        {UINT32_MAX,"8K source unsupported","8K原始图像不支持"}
    };
    for(unsigned i=0;i<sizeof source_details/sizeof *source_details;++i){
        last_failure=IQ4_JPEG_FAILURE_8K_SOURCE55;last_detail=source_details[i].detail;
        chinese=0;label(children[3],4,source_details[i].en);
        chinese=1;label(children[3],4,source_details[i].zh);
    }
    last_detail=IQ4_JPEG8K_DETAIL_CACHE80;
    for(unsigned i=1;i<3;++i){last_failure=failures[i];chinese=0;label(children[3],4,english[i]);chinese=1;label(children[3],4,translated[i]);}
    label(menu,3,"JPEG尺寸");label(menu,4,"8K");label(children[1],4,"已选择");label(children[2],3,"JPEG质量");
    chinese=0;assert(activate(children[0])==1&&choice==0);label(menu,4,"4K");
    for(unsigned i=5;i<region_count;++i)free((void *)regions[i].base);free(stock);
    puts("PASS actual JPEG submenu callbacks: 4K/8K selection, no fake success on rejected save/UI, exact stock pins, quality100, eight Chinese/English source details, unknown-detail fallback and stage isolation");return 0;
}
