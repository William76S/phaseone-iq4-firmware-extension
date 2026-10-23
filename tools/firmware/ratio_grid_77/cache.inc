/* One UI-only geometric cache. It holds no source/LCD pixel ownership. The
 * short lock covers copies only; native calls are always outside the lock. */
typedef struct {uintptr_t sp,lv,grid,surface;unsigned mode,zoom,pending,applied;uint64_t epoch;
 Iq4GridGeometry77 g;F1Rect16 parent,local;} GridCache77;
static GridCache77 grid_cache77;
static unsigned grid_lock77;
static uint64_t grid_epoch77;
static int grid_take77(void){unsigned e=0;return __atomic_compare_exchange_n(&grid_lock77,&e,1,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
static void grid_drop77(void){__atomic_store_n(&grid_lock77,0,__ATOMIC_RELEASE);}
static void grid_clear77(void){__atomic_add_fetch(&grid_epoch77,1,__ATOMIC_ACQ_REL);if(grid_take77()){grid_cache77.pending=0;grid_cache77.applied=0;grid_drop77();}}
static void grid_publish77(uintptr_t sp,uintptr_t lv,uintptr_t grid,uintptr_t surface,unsigned mode,
 const Iq4GridGeometry77*g,const F1Rect16*parent){
 if(!grid_take77())return;
 grid_cache77=(GridCache77){sp,lv,grid,surface,mode,iq4_digital_zoom_active_132(),1,0,__atomic_load_n(&grid_epoch77,__ATOMIC_ACQUIRE),*g,*parent,g->full};
 grid_cache77.local.x-=parent->x;grid_cache77.local.y-=parent->y;
 grid_drop77();
}
