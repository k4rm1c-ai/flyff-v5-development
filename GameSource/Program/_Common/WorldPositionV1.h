#ifndef FV5_WORLD_POSITION_V1_H
#define FV5_WORLD_POSITION_V1_H
#include <float.h>
#include <stdint.h>
namespace WorldPositionV1 {
inline bool Finite(float x,float y,float z) {
    return _finite((double)x)&&_finite((double)y)&&_finite((double)z);
}
// Original terrain keeps its fixed MPU and existing four-unit edge margin.
// Compare before converting to an integer; negative fractions, infinities
// and values outside the integer range must never alias a valid tile.
inline bool InBounds(float x,float z,int width,int height,int tileSize,int mpu,double margin) {
    if(!_finite((double)x)||!_finite((double)z)||width<=0||height<=0||
       tileSize<=0||mpu<=0||!_finite(margin)||margin<0.0)return false;
    const double xmax=(double)width*tileSize*mpu-margin;
    const double zmax=(double)height*tileSize*mpu-margin;
    return x>=0.0f&&z>=0.0f&&(double)x<xmax&&(double)z<zmax;
}
inline bool ValidRange(float range) { return _finite((double)range)&&range>=0.0f; }
// Preserve the native movement margin separately for each map axis.
inline float ClipAxis(float original,float delta,int tiles,int tileSize,int mpu,float margin) {
    if(!Finite(original,delta,margin)||tiles<=0||tileSize<=0||mpu<=0||margin<0.0f)return original;
    const double span=(double)tiles*tileSize*mpu;
    if(span<=2.0*margin)return (float)(span*0.5);
    const double target=(double)original+delta;
    if(target<margin)return margin;
    if(target>span-margin)return (float)(span-margin);
    return (float)target;
}
inline bool ValidSaveLocation(uint32_t world,float x,float y,float z) {
    return world!=0&&world!=UINT32_MAX&&Finite(x,y,z)&&x>=0.0f&&z>=0.0f;
}
inline bool RevivalMode(bool chaotic,bool requestedChaotic) {
    return chaotic==requestedChaotic;
}
inline double DistanceSquared(float ax,float ay,float az,float bx,float by,float bz) {
    const double x=(double)ax-bx,y=(double)ay-by,z=(double)az-bz;
    return x*x+y*y+z*z;
}
}
#endif
