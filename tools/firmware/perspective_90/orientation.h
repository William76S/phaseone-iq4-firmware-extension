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
 /* Compare in the signed domain. Adding 360 to a negative float loses
  * the first four representable values below -45 degrees. Native ties
  * choose the lowest clockwise angle in the 0, 90, 180, 270 table. */
 if(roll>=-45&&roll<=45)*out=0;
 else if(roll>45&&roll<=135)*out=90;
 else if(roll<-45&&roll>-135)*out=270;
 else *out=180;
 return 1;
}
#endif
