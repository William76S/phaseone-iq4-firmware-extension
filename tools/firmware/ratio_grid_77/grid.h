#ifndef IQ4_RATIO_GRID77_H
#define IQ4_RATIO_GRID77_H
#include "../../../src/display/ratio_mask_display.h"
typedef struct {F1Rect16 full, written;} Iq4GridGeometry77;
int iq4_ratio_grid_geometry_77(const F1Facts16*,unsigned,Iq4GridGeometry77*);
uintptr_t iq4_ratio_grid_bounds_77(void*,const F1Rect16*,uintptr_t);
unsigned iq4_ratio_grid_dispatch_77(void*,void*,const F1Rect16*,const F1Rect16*,unsigned,uintptr_t);
#endif
