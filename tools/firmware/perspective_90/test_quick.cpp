#define IQ4_RATIO_QUICK_HOST
#include "../display_pin_compat_77/ratio_quick.cpp"
#include <cassert>
#include <cstdlib>
#include <cstdio>
#include <map>
#include <vector>
static unsigned pc_enabled,pc_focal,rm_mode,shown,closed,invalidated,paints;
static bool pins_valid=true;
static std::map<void*,bool> visible_state;
static std::map<void*,void*> parents;
static std::map<void*,std::vector<void*>> items;
static std::map<void*,int> heights;
static int rm_root,pc_root;
static void *expected_resource;
extern "C" unsigned iq4_pc_enabled_90(){return pc_enabled;}
extern "C" unsigned iq4_pc_focal_90(){return pc_focal;}
extern "C" void iq4_pc_enable_90(unsigned n){pc_enabled=n;}
extern "C" void iq4_pc_set_focal_90(unsigned n){pc_focal=n;}
extern "C" Pc90View iq4_pc_view_90(){return {};}
extern "C" void *iq4_pc_menu_root_90(){return &pc_root;}
extern "C" unsigned iq4_f1_mode_get_01(){return rm_mode;}
extern "C" int iq4_f1_toggle_on_ui_01(){rm_mode=!rm_mode;return 1;}
extern "C" void *iq4_f1_quick_menu_root_on_ui_01(){return &rm_root;}
extern "C" uintptr_t quick_test_word(uintptr_t a){assert(a>=0xb84c28&&a<0xb84dd0);return 0;}
extern "C" bool quick_test_pins(){return pins_valid;}
extern "C" void *quick_test_new(size_t n){return calloc(1,n);}
extern "C" void quick_test_delete(void*p){free(p);}
extern "C" void quick_test_button_ctor(void*p,int32_t w,int32_t h,bool b){assert(w==150&&!b);heights[p]=h;}
extern "C" void quick_test_button_dtor(void*p){heights.erase(p);}
extern "C" Rect quick_test_background(void*,void*,const Rect*d,const Rect*){return *d;}
extern "C" void quick_test_icon_ctor(void*p,int32_t w,int32_t h,void*r,uint32_t id,bool b,const Color*fg,const Color*){
 assert(r==expected_resource);
 assert(w==30&&h==30&&b&&(id==1209||id==38));if(id==1209)assert(fg->r==0&&fg->g==174&&fg->b==239);visible_state[p]=true;
}
extern "C" void quick_test_attach(void*p,void*c,int32_t x,int32_t y,uint32_t f,int32_t i){assert(x==10&&y==10);assert((f==0&&i==0)||(f==6&&i==10));parents[c]=p;}
extern "C" void quick_test_stack_append(void*p,void*c){items[p].push_back(c);parents[c]=p;}
extern "C" void quick_test_detach(void*p){assert(parents.count(p));parents.erase(p);}
extern "C" void quick_test_native_delete(void*p){visible_state.erase(p);free(p);}
extern "C" void quick_test_bind(void*,void*,uint64_t f,unsigned t){assert(f==0x100000100ULL&&(t==0||t==own_tag));}
extern "C" void quick_test_visible(void*p,bool b){visible_state[p]=b;}
extern "C" void quick_test_invalidate(void*){++invalidated;}
extern "C" void quick_test_fill(void*,const Rect*r,const Rect*c,const Color*){assert(r->x>=c->x&&r->y>=c->y&&r->x+r->width<=c->x+c->width&&r->y+r->height<=c->y+c->height);++paints;}
extern "C" void quick_test_popup_ctor(void*p,void*,void*n,uint32_t w,bool b){assert(p&&!n&&w==750&&b);}
extern "C" void quick_test_popup_set(void*,void*r){assert(!r||r==&pc_root||r==&rm_root);}
extern "C" void quick_test_popup_show(void*){++shown;}
extern "C" void quick_test_popup_close(void*){++closed;}
extern "C" void quick_test_popup_dtor(void*){}
int main(){
 alignas(16) unsigned char lv[0x390]={},manager[0x100]={},left[0x228]={},right[0x228]={},stock[0xd0]={},other[0xb0]={},icon[0xa0]={},resource[16]={};
 expected_resource=resource;
 put<uintptr_t>(lv,0,0xb9a9d8);put<uintptr_t>(lv,0xb0,(uintptr_t)manager);put<uintptr_t>(lv,0x380,(uintptr_t)stock);
 put<uintptr_t>(manager,0,0xb8f358);put<uintptr_t>(manager,0x80,(uintptr_t)manager+0x78);
 put<uintptr_t>(left,0,0xb8b3f8);put<int>(left,0x224,20);put<uintptr_t>(right,0,0xb8b3f8);
 put<uintptr_t>(stock,0,0xb86a10);put<uintptr_t>(stock,0xa0,(uintptr_t)icon);
 put<uintptr_t>(icon,0,0xb848f0);put<uintptr_t>(icon,0x80,(uintptr_t)resource);
 put<uintptr_t>(other,0,0xb8c7b0);put<uintptr_t>(other,0xa0,(uintptr_t)resource);
 iq4_pc_quick_append_90(left,other,lv);assert(!first);pins_valid=false;iq4_pc_quick_append_90(left,stock,lv);assert(!first);pins_valid=true;
 put<int>(left,0x224,21);iq4_pc_quick_append_90(left,stock,lv);assert(!first);put<int>(left,0x224,20);
 put<uintptr_t>(stock,0,0xb8c7b0);iq4_pc_quick_append_90(left,stock,lv);assert(!first);put<uintptr_t>(stock,0,0xb86a10);
 put<uintptr_t>(icon,0,0);iq4_pc_quick_append_90(left,stock,lv);assert(!first);put<uintptr_t>(icon,0,0xb848f0);
 put<uintptr_t>(icon,0x80,0);iq4_pc_quick_append_90(left,stock,lv);assert(!first);put<uintptr_t>(icon,0x80,(uintptr_t)resource);
 iq4_pc_quick_append_90(left,stock,lv);Quick *pc=first;assert(pc&&pc->perspective&&items[left].size()==1&&heights[pc->button]==80&&!visible_state[pc->check]);
 iq4_pc_quick_append_90(left,stock,lv);assert(first==pc&&items[left].size()==1);
 /* Maximum occupied height with original exposure scale visible: four
  * buttons, five 20px gaps, <=480; hidden scale reduces this by120px. */
 assert(3*100+heights[pc->button]+5*20==480);assert(2*100+heights[pc->button]+4*20==360);
 uint32_t tap=1;notification(&pc->observer,pc->button,&tap,own_tag);
 assert(!pc_enabled&&!visible_state[pc->check]&&shown==1&&!pc_focal);
 iq4_pc_set_focal_90(105);assert(!pc_enabled);
 uint32_t event[4]={1,0,0,0};notification(&pc->observer,pc->button,event,own_tag);assert(pc_enabled&&visible_state[pc->check]&&rm_mode==0);
 alignas(8) unsigned char gesture[0xc8]={};put<uint32_t>(gesture,0xc4,123);event[0]=32;put<uintptr_t>(event,8,(uintptr_t)gesture);
 notification(&pc->observer,pc->button,event,own_tag);assert(shown==2&&pc_enabled);notification(&pc->observer,pc->button,event,own_tag);assert(shown==2);
 Rect d={0xb73b98,0,0,150,80};draw(pc,manager,&d,&d);assert(paints>20);
 iq4_ratio_quick_append_on_ui_01(right,other,lv);assert(first!=pc&&!first->perspective&&heights[first->button]==100);
 event[0]=1;notification(&first->observer,first->button,event,own_tag);assert(rm_mode==1&&pc_enabled==1);
 notification(&pc->observer,pc->button,event,own_tag);assert(!pc_enabled&&rm_mode==1);
 iq4_ratio_quick_cleanup_on_ui_01(lv);assert(!first&&parents.empty()&&heights.empty()&&visible_state.empty());
 puts("PASS left native toolbar, fourth-slot fit, icon bounds, blue dot, tap/hold separation, independent ratio button and cleanup");
}
