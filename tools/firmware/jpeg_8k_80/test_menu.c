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
static uint32_t choice,stage=100,last_failure,last_detail,last_mode=2;
static void *children[7],*submenu,*timing_page,*timing_children[13];
static unsigned timing_children_count,timing_present=1,tether_state;
static void *crop_page,*crop_children[IQ4_JPEG_CROP_CHOICES112];
static unsigned crop_children_count,crop_choice,crop_get_unavailable,crop_set_rejected,crop_set_calls;
uint32_t iq4_tether_status_97(void){return tether_state;}
static struct Iq4Jpeg8kTiming80 timing;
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
int iq4_stock_jpeg_quality_get_02(uint32_t *out){*out=100;return 1;}
int iq4_stock_jpeg_last_failure_mode_80(uint32_t *out,uint32_t *detail,uint32_t *mode){*out=last_failure;*detail=last_detail;*mode=last_mode;return 1;}
int iq4_jpeg8k_timing_80(struct Iq4Jpeg8kTiming80 *out){
    if(!timing_present)return 0;assert(out);*out=timing;return 1;
}
int iq4_f4_menu_new_03(size_t bytes,void **out){
    *out=calloc(1,bytes);assert(*out);region(*out,bytes);++allocations;return 1;
}
int iq4_f4_menu_ctor_03(uintptr_t ctor,void *p){assert(p&&(ctor==0x4e5744||ctor==0x4e9d30));return 1;}
int iq4_f4_menu_append_03(void *menu,void *child){
    if(!submenu)submenu=menu;
    uint32_t title;memcpy(&title,(char*)menu+0x14,4);
    if(submenu==menu){assert(child_count<7);children[child_count++]=child;}
    else if(title==IQ4_L10N_JPEG_CROP112){
        if(!crop_page)crop_page=menu;assert(crop_page==menu&&crop_children_count<IQ4_JPEG_CROP_CHOICES112);
        crop_children[crop_children_count++]=child;
    }else{if(!timing_page)timing_page=menu;assert(timing_page==menu&&timing_children_count<13);timing_children[timing_children_count++]=child;}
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
    assert(menu!=original&&menu==submenu&&allocations==31&&child_count==7);
    assert(iq4_stock_jpeg_size_child_02(parent,original,0x4f052c)==menu&&allocations==31);
    assert(timing_page&&children[6]==timing_page&&timing_children_count==13);
    assert(crop_page&&children[5]==crop_page&&crop_children_count==10);
    memcpy(&title,(char *)menu+0x14,4);assert(title==IQ4_L10N_JPEG_SIZE70);
    label(menu,3,"JPEG Size");label(menu,4,"4K");
    label(children[0],3,"4K");label(children[1],3,"24MP");
    label(children[2],3,"JPEG Quality");label(children[2],4,"100");
    label(children[3],4,"Ready");
    label(children[4],3,"Tether Transfer");label(children[4],4,"No transfer yet");
    tether_state=4;label(children[4],4,"Host received");
    chinese=1;label(children[4],3,"联机传输");label(children[4],4,"电脑已接收");
    tether_state=5;label(children[4],4,"联机传输失败");chinese=0;
    assert(!activate(children[4]));
    label(timing_page,3,"JPEG Timing");label(timing_page,4,"Waiting for 4K / 24MP shot");
    memcpy(&title,(char *)timing_page+0x14,4);assert(title==IQ4_L10N_JPEG_TIMING70);
    assert(!strcmp(iq4_l10n_title_text_70(NULL,title),"JPEG Timing"));
    for(unsigned i=0;i<13;++i)assert(!activate(timing_children[i]));
    assert(!set_calls); /* Measurement rows never change output settings. */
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
    assert(!activate(children[2])&&!activate(children[3])&&set_calls==old_calls);
    get_unavailable=1;label(menu,4,"");label(children[0],4,"");label(children[1],4,"");get_unavailable=0;
    for(unsigned invalid=1;invalid<=3;invalid+=2){choice=invalid;
        label(menu,4,"");label(children[0],4,"");label(children[1],4,"");}
    choice=2;
    static const uint32_t failures[]={IQ4_JPEG_FAILURE_8K_SOURCE55,IQ4_JPEG_FAILURE_8K_RESOURCE55,IQ4_JPEG_FAILURE_8K_RENDER55};
    static const char *english[]={"JPEG source unsupported","JPEG buffer unavailable","JPEG render failed"};
    static const char *translated[]={"JPEG原始图像不支持","JPEG工作内存不足","JPEG渲染失败"};
    static const char *english24[]={"24MP source unsupported","24MP buffer unavailable","24MP render failed"};
    static const char *translated24[]={"24MP原始图像不支持","24MP工作内存不足","24MP渲染失败"};
    /* Frozenfailure mode keeps24MP errors independent of later selection;
     * removed/unknown modes use genericerrors and never reveal retired8K. */
    for(unsigned selected=0;selected<3;selected+=2){choice=selected;
        for(unsigned i=0;i<3;++i){last_failure=failures[i];last_mode=2;
            chinese=0;label(children[3],4,english24[i]);chinese=1;label(children[3],4,translated24[i]);
            for(unsigned generic=0;generic<2;++generic){last_mode=generic;
                chinese=0;label(children[3],4,english[i]);chinese=1;label(children[3],4,translated[i]);}
        }
    }
    /* The realcallback consumes one stage/detail snapshot. Only SOURCE
     * interprets detail; unknown values retain the general24MP message. */
    static const struct {uint32_t detail;const char *en,*zh;} source_details[]={
        {IQ4_JPEG8K_DETAIL_INTERFACE80,"24MP interface mismatch","24MP接口不匹配"},
        {IQ4_JPEG8K_DETAIL_SIZE80,"24MP source size unsupported","24MP原始尺寸不支持"},
        {IQ4_JPEG8K_DETAIL_CACHE80,"24MP RAW cache unavailable","24MP原始缓存不可用"},
        {IQ4_JPEG8K_DETAIL_ORIENTATION80,"24MP orientation unsupported","24MP方向不支持"},
        {IQ4_JPEG8K_DETAIL_METADATA80,"24MP source metadata mismatch","24MP原始信息不匹配"},
        {IQ4_JPEG8K_DETAIL_REQUEST80,"24MP render request mismatch","24MP渲染请求不匹配"},
        {IQ4_JPEG8K_DETAIL_FILE_SOURCE80,"24MP file source unsupported","24MP文件来源未接通"},
        {IQ4_JPEG8K_DETAIL_IDENTITY80,"24MP photo identity mismatch","24MP照片身份不匹配"},
        {0,"24MP source unsupported","24MP原始图像不支持"},
        {UINT32_MAX,"24MP source unsupported","24MP原始图像不支持"}
    };
    last_mode=2;choice=0;
    for(unsigned i=0;i<sizeof source_details/sizeof *source_details;++i){
        last_failure=IQ4_JPEG_FAILURE_8K_SOURCE55;last_detail=source_details[i].detail;
        chinese=0;label(children[3],4,source_details[i].en);
        chinese=1;label(children[3],4,source_details[i].zh);
    }
    last_detail=IQ4_JPEG8K_DETAIL_CACHE80;
    for(unsigned i=1;i<3;++i){last_failure=failures[i];chinese=0;label(children[3],4,english24[i]);chinese=1;label(children[3],4,translated24[i]);}
    choice=2;label(menu,3,"JPEG尺寸");label(menu,4,"2400万像素");
    label(children[1],4,"已选择");label(children[2],3,"JPEG质量");
    label(timing_page,3,"JPEG耗时");
    assert(!strcmp(iq4_l10n_title_text_70(NULL,IQ4_L10N_JPEG_TIMING70),"JPEG耗时"));
    static const char *timing_names_en[]={"Total","Render request","RAW decode","RAW cache","RAW processing","RGB/mono packing","Assembly","JPEG encoding","Card write","Tiles","Render includes","JPEG Size","Status"};
    static const char *timing_names_zh[]={"总计","渲染请求","RAW解码","RAW缓存","RAW处理","RGB/灰度转换","拼接","JPEG编码","写卡","块数","渲染包含","JPEG尺寸","状态"};
    for(unsigned language=0;language<2;++language){
        chinese=language;
        for(unsigned i=0;i<13;++i)label(timing_children[i],3,language?timing_names_zh[i]:timing_names_en[i]);
        label(timing_children[10],4,language?"解码、缓存、处理及转换":"Decode + cache + processing + packing");
        memset(&timing,0,sizeof timing);
        label(timing_children[0],4,language?"待拍摄4K/24MP":"Waiting for 4K / 24MP shot");
        label(timing_children[11],4,language?"待拍摄4K/24MP":"Waiting for 4K / 24MP shot");
        timing.active=1;timing.mode=0;
        label(timing_page,4,language?"测量中":"Measuring");
        label(timing_children[0],4,language?"测量中":"Measuring");label(timing_children[11],4,"4K");
        timing.mode=2;label(timing_children[11],4,language?"2400万像素":"24MP");
        timing.active=0;timing.valid=1;timing.serial=3;timing.tiles=1;timing.mode=0;
        timing.total_ns=UINT64_C(8000123456);timing.render_ns=UINT64_C(4000987654);
        timing.decode_ns=UINT64_C(1300000000);timing.cache_ns=UINT64_C(100000000);
        timing.process_ns=UINT64_C(2600000000);timing.pack_ns=UINT64_C(123456789);timing.assemble_ns=UINT64_C(200000000);
        timing.encode_ns=UINT64_C(3000000000);timing.write_ns=UINT64_C(700000000);
        const struct Iq4Jpeg8kTiming80 before=timing;
        const char *values[]={"8000.1 ms","4000.9 ms","1300.0 ms","100.0 ms","2600.0 ms","123.4 ms","200.0 ms","3000.0 ms","700.0 ms","1"};
        for(unsigned i=0;i<10;++i)label(timing_children[i],4,values[i]);
        label(timing_page,4,language?"测量完成":"Measured");
        label(timing_children[12],4,language?"测量完成":"Measured");
        /*24MP is selected now, but the successful4K task still displays4K. */
        choice=2;label(timing_children[11],4,"4K");assert(!memcmp(&timing,&before,sizeof timing));
        choice=0;timing.mode=2;label(timing_children[11],4,language?"2400万像素":"24MP");
        timing.mode=1;label(timing_children[11],4,language?"不可用":"Unavailable");timing.mode=2;
        timing.result=11;label(timing_children[12],4,language?"测量失败":"Measurement failed");
        label(timing_children[0],4,"8000.1 ms"); /* Failed captures retain useful durations. */
        timing.clock_error=1;label(timing_children[0],4,language?"计时不可用":"Timing unavailable");
        timing.clock_error=0;timing_present=0;
        label(timing_page,4,language?"待拍摄4K/24MP":"Waiting for 4K / 24MP shot");timing_present=1;
    }
    chinese=0;timing.total_ns=UINT64_MAX;label(timing_children[0],4,"18446744073709.5 ms");
    char bounded[12];memset(bounded,0x5a,sizeof bounded);
    ((Text)table(timing_children[0])[4])(timing_children[0],bounded,5);
    assert(bounded[4]==0&&bounded[5]==0x5a); /* Nativebytebufferbound checked. */
    memset(&timing,0,sizeof timing);label(timing_page,4,"Waiting for 4K / 24MP shot");
    chinese=0;assert(activate(children[0])==1&&choice==0);label(menu,4,"4K");
    /* Crop is independent of both the JPEG Size policy and any LV mask.
     * The UI shows eight ratios, Off and Follow, with the same callbacks/title
     * in both languages. Rejected/busy saves never produce a false check. */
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
    for(chinese=0;chinese<2;++chinese){last_failure=IQ4_JPEG_FAILURE_CROP112;
        label(children[3],4,chinese?"JPEG裁切失败":"JPEG crop failed");}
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
    prior_crop_calls=crop_set_calls;
    for(unsigned row=0;row<13;++row)assert(!activate(timing_children[row]));
    assert(crop_set_calls==prior_crop_calls);
    for(unsigned i=5;i<region_count;++i)free((void *)regions[i].base);free(stock);
    puts("PASS actual JPEG submenu callbacks: independent crop Off/eight ratios/Follow intent, bilingual titles/selection, unavailable/busy/wrong-queue guards; only4K/24MP choices with non-contiguous0/2, quality100/status, frozenfailure mode, source details, titled read-only4K/24MP timing, no retired8K labels, Chinese/English, inclusive render timings including independentpacking and bounded formatting");return 0;
}
