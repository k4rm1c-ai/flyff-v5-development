#ifndef FV5_MONSTER_HOME_LEASH_V1_H
#define FV5_MONSTER_HOME_LEASH_V1_H
#include <cmath>
namespace MonsterHomeLeashV1 {
inline bool Within(double x,double z,double homeX,double homeZ,double radius){
    if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(homeX)||!std::isfinite(homeZ)||
       !std::isfinite(radius)||radius<0)return false;
    const double dx=x-homeX,dz=z-homeZ;
    return dx*dx+dz*dz<=radius*radius;
}
}
#endif
