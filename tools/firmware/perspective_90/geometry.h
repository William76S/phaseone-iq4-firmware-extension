#ifndef IQ4_PERSPECTIVE_GEOMETRY90_H
#define IQ4_PERSPECTIVE_GEOMETRY90_H
#include "orientation.h"
/* Pinhole, zero-shift lens model. Coordinates: x right, y down, z forward.
 * H = Rx(pitch) Rz(roll). Pitch and roll are degrees. A centred rectangle in
 * the levelled plane is inscribed in the transformed source quadrilateral;
 * its four inverse projections are the guide on the unmodified LV image.
 * The pitch-only JPEG path also uses this same crop (roll=0). */
typedef struct {float x,y;} Pc90Point;
typedef struct {Pc90Point point[4];unsigned retained_percent;
 float centre_y,half_y,aspect,ax,ay,sin_pitch,cos_pitch;} Pc90Plan;
static float pc90_abs(float v){return v<0?-v:v;}
static int pc90_finite(float v){return v==v&&v>-1.0e20f&&v<1.0e20f;}
/* Restricted +/-35 degrees. Taylor errors below 2e-7 within this interval;
 * fixed work avoids adding a new vendor/libm ABI to the firmware. */
static void pc90_sincos(float degrees,float *s,float *c){
 float x=degrees*0.017453292519943295f,z=x*x;
 *s=x*(1+z*(-1.0f/6+z*(1.0f/120+z*(-1.0f/5040+z/362880))));
 *c=1+z*(-1.0f/2+z*(1.0f/24+z*(-1.0f/720+z*(1.0f/40320-z/3628800))));
}
static int pc90_project(const float m[9],Pc90Point p,Pc90Point *q){
 float z=m[6]*p.x+m[7]*p.y+m[8];
 if(!(z>0.15f))return 0;
 q->x=(m[0]*p.x+m[1]*p.y+m[2])/z;
 q->y=(m[3]*p.x+m[4]*p.y+m[5])/z;
 return pc90_finite(q->x)&&pc90_finite(q->y);
}
static int pc90_plan(float roll,float pitch,float focal,float width,float height,Pc90Plan *plan){
 if(!plan||!pc90_finite(roll)||!pc90_finite(pitch)||pc90_abs(roll)>30||pc90_abs(pitch)>35||
    !(focal>=20&&focal<=250&&width>1&&width<60&&height>1&&height<60))return 0;
 float sr,cr,sp,cp;pc90_sincos(roll,&sr,&cr);pc90_sincos(pitch,&sp,&cp);
 float m[9]={cr,-sr,0,cp*sr,cp*cr,-sp,sp*sr,sp*cr,cp};
 float inv[9]={cr,cp*sr,sp*sr,-sr,cp*cr,sp*cr,0,-sp,cp};
 float ax=width/(2*focal),ay=height/(2*focal),aspect=width/height;
 Pc90Point p[4]={{-ax,-ay},{ax,-ay},{ax,ay},{-ax,ay}},q[4],centre;
 for(unsigned i=0;i<4;++i)if(!pc90_project(m,p[i],&q[i]))return 0;
 if(!pc90_project(m,(Pc90Point){0,0},&centre))return 0;
 float half=1.0e10f;
 for(unsigned i=0;i<4;++i){
  Pc90Point a=q[i],b=q[(i+1)%4];float A=a.y-b.y,B=b.x-a.x,C=a.x*b.y-b.x*a.y;
  float inside=A*centre.x+B*centre.y+C,rate=pc90_abs(A)*aspect+pc90_abs(B);
  if(!(inside>0&&rate>0))return 0;
  float bound=inside/rate;if(bound<half)half=bound;
 }
 /* A visible 1% margin, including at zero tilt; never a claim of optimal crop. */
 half*=0.98f;
 if(!(half>0.005f&&half<10))return 0;
 Pc90Point corrected[4]={{centre.x-half*aspect,centre.y-half},{centre.x+half*aspect,centre.y-half},
  {centre.x+half*aspect,centre.y+half},{centre.x-half*aspect,centre.y+half}};
 for(unsigned i=0;i<4;++i){
  Pc90Point v;if(!pc90_project(inv,corrected[i],&v))return 0;
  v.x=0.5f+v.x/(2*ax);v.y=0.5f+v.y/(2*ay);
  if(v.x<0||v.x>1||v.y<0||v.y>1)return 0;
  plan->point[i]=v;
 }
 float area=0;
 for(unsigned i=0;i<4;++i){Pc90Point a=plan->point[i],b=plan->point[(i+1)%4];area+=a.x*b.y-b.x*a.y;}
 if(!(area>0&&area<=2.001f))return 0;
 plan->retained_percent=(unsigned)(area*50+0.5f);
 plan->centre_y=centre.y;plan->half_y=half;plan->aspect=aspect;
 plan->ax=ax;plan->ay=ay;plan->sin_pitch=sp;plan->cos_pitch=cp;return 1;
}
/* Native JPEG rendering has already applied these quarter turns. Its pitch
 * is the optical-axis elevation, atan2(-Az,sqrt(Ax*Ax+Ay*Ay)), not a sensor
 * x-axis Euler angle. Keep that signed angle and put the physical sensor
 * dimensions in the SAME upright coordinate system as the immutable RGB.
 * No roll correction, pixel rotation or additional output sizing occurs. */
static inline int pc90_plan_oriented(int32_t rotation,float pitch,float focal,
                             float sensor_width,float sensor_height,Pc90Plan *plan){
 if(!pc90_rotation_101(rotation,&rotation))return 0;
 float width=sensor_width,height=sensor_height;
 if(rotation==90||rotation==270){width=sensor_height;height=sensor_width;}
 return pc90_plan(0,pitch,focal,width,height,plan);
}
/* The LCD can continue showing the sensor-coordinate image while JPEG RGB
 * is upright. Invert the exact renderer quarter turn for GUIDE POINTS only;
 * never feed such remapped guide points back to the upright resampler. */
static inline int pc90_sensor_point(int32_t rotation,Pc90Point upright,Pc90Point *sensor){
 if(!sensor||!pc90_finite(upright.x)||!pc90_finite(upright.y)||
    upright.x<0||upright.x>1||upright.y<0||upright.y>1||
    !pc90_rotation_101(rotation,&rotation))return 0;
 if(rotation==0)*sensor=upright;
 else if(rotation==90)*sensor=(Pc90Point){upright.y,1-upright.x};
 else if(rotation==180)*sensor=(Pc90Point){1-upright.x,1-upright.y};
 else if(rotation==270)*sensor=(Pc90Point){1-upright.y,upright.x};
 else return 0;
 return 1;
}
#endif
