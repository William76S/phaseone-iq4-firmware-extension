/* Selected only at exact LV set-bounds BL 51dea4. Still execute the original
 * setter once, preserving its ordinary side effects and native return. */
uintptr_t iq4_ratio_grid_bounds_77(void*grid,const F1Rect16*original,uintptr_t sp){
 F1Rect16 selected;const F1Rect16*use=original;unsigned mode=iq4_f1_mode_get_01();
 if(grid_take77()){
  if(grid_cache77.pending&&grid_cache77.epoch==__atomic_load_n(&grid_epoch77,__ATOMIC_ACQUIRE)&&grid_cache77.sp==sp&&grid_cache77.grid==(uintptr_t)grid&&
     grid_cache77.mode==mode&&grid_cache77.zoom==iq4_digital_zoom_active_132()&&
     (mode>=1||grid_cache77.zoom)&&mode<IQ4_RATIO_MASK_MODE_COUNT){
   selected=grid_cache77.local;use=&selected;grid_cache77.applied=1;
  }else grid_cache77.applied=0;
  grid_cache77.pending=0;grid_drop77();
 }
#ifdef IQ4_F1_DISPLAY16_HOST
 extern uintptr_t iq4_grid_fixture_bounds_77(void*,const F1Rect16*);
 return iq4_grid_fixture_bounds_77(grid,use);
#else
 return ((uintptr_t(*)(void*,const F1Rect16*))(uintptr_t)0x457a7c)(grid,use);
#endif
}
static int grid_intersect77(F1Rect16*a,const F1Rect16*b){
 int64_t l=a->x>b->x?a->x:b->x,t=a->y>b->y?a->y:b->y;
 int64_t r=(int64_t)a->x+a->w,rb=(int64_t)b->x+b->w;
 int64_t d=(int64_t)a->y+a->h,db=(int64_t)b->y+b->h;
 if(rb<r)r=rb;if(db<d)d=db;
 if(r<=l||d<=t)return 0;
 a->x=(int32_t)l;a->y=(int32_t)t;a->w=(int32_t)(r-l);a->h=(int32_t)(d-t);return 1;
}
/* Exact native tree child dispatch 4abf7c: x19 is the original virtual target.
 * No class/vtable replacement. All non-matching calls preserve that target and
 * their original arguments. The full bounds remain un-clipped for layout;
 * only the separate paint clip is intersected with actual written pixels. */
unsigned iq4_ratio_grid_dispatch_77(void*grid,void*surface,const F1Rect16*parent,
 const F1Rect16*clip,unsigned forced,uintptr_t target){
 F1Rect16 selected;const F1Rect16*use=clip;GridCache77 c;unsigned matched=0;
 unsigned mode=iq4_f1_mode_get_01();
 if(target==0x4abd24&&(mode>=1||iq4_digital_zoom_active_132())&&mode<IQ4_RATIO_MASK_MODE_COUNT&&grid_take77()){
  c=grid_cache77;grid_drop77();
  if(c.applied&&c.epoch==__atomic_load_n(&grid_epoch77,__ATOMIC_ACQUIRE)&&c.mode==mode&&c.zoom==iq4_digital_zoom_active_132()&&c.grid==(uintptr_t)grid&&c.surface==(uintptr_t)surface&&
     parent&&clip&&same(parent,&c.parent)&&shape(clip)&&
     ptr((uintptr_t)grid)==0xba6540&&ptr((uintptr_t)grid+8)==c.lv&&
     same(&c.local,&(F1Rect16){ptr((uintptr_t)grid+0x28),
       (int32_t)u32((uintptr_t)grid+0x30),(int32_t)u32((uintptr_t)grid+0x34),
       (int32_t)u32((uintptr_t)grid+0x38),(int32_t)u32((uintptr_t)grid+0x3c)}))matched=1;
 }
 if(matched){
  selected=*clip;
  if(!grid_intersect77(&selected,&c.g.full)||!grid_intersect77(&selected,&c.g.written))return 0;
  use=&selected;
 }
#ifdef IQ4_F1_DISPLAY16_HOST
 extern unsigned iq4_grid_fixture_dispatch_77(void*,void*,const F1Rect16*,const F1Rect16*,unsigned,uintptr_t);
 return iq4_grid_fixture_dispatch_77(grid,surface,parent,use,forced,target);
#else
 return ((unsigned(*)(void*,void*,const F1Rect16*,const F1Rect16*,unsigned))target)(grid,surface,parent,use,forced);
#endif
}
#ifdef IQ4_F1_DISPLAY16_HOST
void iq4_grid_fixture_publish_77(uintptr_t sp,uintptr_t lv,uintptr_t grid,uintptr_t surface,
 unsigned mode,const Iq4GridGeometry77*g,const F1Rect16*p){grid_publish77(sp,lv,grid,surface,mode,g,p);}
void iq4_grid_fixture_clear_77(void){grid_clear77();}
#endif
