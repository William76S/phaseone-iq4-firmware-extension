#ifndef IQ4_PC_ORIENTATION101_H
#define IQ4_PC_ORIENTATION101_H
#include <stdint.h>
/* Native photo-node angles are clockwise output pixel rotation in degrees.
 * No arbitrary-angle rotation or roll leveling is introduced here. */
static inline int pc90_rotation_101(int32_t angle,int32_t *out){
 if(!out)return 0;
 if(angle==-90)angle=270;
 if(angle!=0&&angle!=90&&angle!=180&&angle!=270)return 0;
 *out=angle;return 1;
}
/* Match the native OrientationGroup's nearest cardinal orientation table.
 * Minor roll inside a quadrant is deliberately ignored; this selects the
 * upright frame axes and does not straighten the horizon. */
static inline int pc90_pose_rotation_101(float roll,int32_t *out){
 if(!out||!(roll>=-180&&roll<=180))return 0;
 if(roll<0)roll+=360;
 float best=361;int32_t selected=0;
 for(int32_t angle=0;angle<360;angle+=90){
  float distance=roll-angle;if(distance<0)distance=-distance;
  if(distance>180)distance=360-distance;
  if(distance<best){best=distance;selected=angle;}
 }
 *out=selected;return 1;
}
#endif
