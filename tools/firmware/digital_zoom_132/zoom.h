#ifndef IQ4_DIGITAL_ZOOM132_H
#define IQ4_DIGITAL_ZOOM132_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { IQ4_ZOOM_NATIVE132, IQ4_ZOOM_4433_132, IQ4_ZOOM_135_132,
       IQ4_ZOOM_APSC132, IQ4_ZOOM_COUNT132 };
typedef struct { int32_t x,y,w,h; } Iq4ZoomRect132;
/* Stage one is a viewfinder mode. These APIs never change capture dimensions. */
unsigned iq4_digital_zoom_mode_132(void);
unsigned iq4_digital_zoom_active_132(void);
/* Preserve the selection but hide an unconfirmed viewfinder crop. */
void iq4_digital_zoom_suspend_157(void);
int iq4_digital_zoom_set_on_ui_132(unsigned);
float iq4_digital_zoom_limit_scale_132(void*,float);
void iq4_digital_zoom_scale_132(void*,float);
/* Resolution changes use a checked path, separate from the void stock hook. */
int iq4_digital_zoom_restore_fit_157(void*,float,float *applied);
void iq4_digital_zoom_pan_132(void*,uint64_t);
void iq4_digital_zoom_initial_offset_132(void*,uint64_t);
#ifdef __cplusplus
}
#endif

/* Exact IQ4 150MP active dimensions, including its half-resolution sampling.
 * Physical extents are in tenths of a millimetre: 53.4 x 40.0 full frame.
 * Both margins are even, retaining the Bayer origin for future RAW research.
 * This geometry alone does not establish an IIQ crop/encoding contract. */
static inline int iq4_digital_zoom_frame_132(unsigned mode,int32_t width,
                                            int32_t height,Iq4ZoomRect132*out){
 if(!out||mode>=IQ4_ZOOM_COUNT132||
    !((width==14204&&height==10652)||(width==7102&&height==5326)))return 0;
 *out=(Iq4ZoomRect132){0,0,width,height};
 if(!mode)return 1;
 const int32_t mmw=mode==IQ4_ZOOM_4433_132?438:mode==IQ4_ZOOM_135_132?360:235;
 const int32_t mmh=mode==IQ4_ZOOM_4433_132?329:mode==IQ4_ZOOM_135_132?240:156;
 const int32_t wanted_w=(int32_t)((int64_t)width*mmw/534);
 const int32_t wanted_h=(int32_t)((int64_t)height*mmh/400);
 out->x=((width-wanted_w+3)/4)*2;
 out->y=((height-wanted_h+3)/4)*2;
 out->w=width-2*out->x;out->h=height-2*out->y;
 return out->w>0&&out->h>0;
}
static inline float iq4_digital_zoom_fit_132(const Iq4ZoomRect132*r,int32_t w,int32_t h){
 if(!r||r->w<=0||r->h<=0||w<=0||h<=0||w>65535||h>65535)return 0;
 const float sx=(float)r->w/(float)w,sy=(float)r->h/(float)h;
 return sx>sy?sx:sy;
}
/* Native pan is the full image's translation; smaller full images receive
 * native centering automatically. Constrain only the chosen format region. */
static inline int32_t iq4_digital_zoom_axis_132(int32_t requested,int32_t full,
 int32_t begin,int32_t extent,int32_t viewport,float scale){
 if(!__builtin_isfinite(scale)||scale<0.25f||full<=0||begin<0||extent<=0||
    (int64_t)begin+extent>full||viewport<=0)return requested;
 const float all=(float)full/scale,size=(float)extent/scale;
 const float native_center=all<(float)viewport?(float)((viewport-(int32_t)all)/2):0;
 float lo,hi;
 if(size<=(float)viewport){lo=hi=((float)viewport-size)*0.5f-(float)begin/scale-native_center;}
 else{lo=(float)viewport-(float)(begin+extent)/scale-native_center;
      hi=-(float)begin/scale-native_center;}
 float value=(float)requested;if(value<lo)value=lo;if(value>hi)value=hi;
 return (int32_t)(value+(value<0?-0.5f:0.5f));
}
#endif
