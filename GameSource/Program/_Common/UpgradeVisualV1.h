#ifndef FV5_UPGRADE_VISUAL_V1_H
#define FV5_UPGRADE_VISUAL_V1_H
namespace UpgradeVisualV1 {
inline int Tier(int level) {
    if(level>=10)return 5;
    if(level>=7)return level-5;
    return level>=4?1:0;
}
inline int ParticleInterval(int tier) {
    // Bounded 16 native slots remain the hard cap; stronger tiers emit
    // more frequently rather than replacing the existing art or color.
    return tier>=5?1:tier>=4?2:tier>=2?3:4;
}
inline bool ValidAnchor(float x,float y,float z) {
    // NaN fails all ordered comparisons; reject infinities and the exact
    // missing-vector sentinel, but accept valid anchors on the X=0 plane.
    return x>=-10000.f&&x<=10000.f&&y>=-10000.f&&y<=10000.f&&
        z>=-10000.f&&z<=10000.f&&(x!=0.f||y!=0.f||z!=0.f);
}
inline bool ValidSegment(float ax,float ay,float az,float bx,float by,float bz) {
    if(!ValidAnchor(ax,ay,az)||!ValidAnchor(bx,by,bz))return false;
    const float x=ax-bx,y=ay-by,z=az-bz;
    return x*x+y*y+z*z>0.000001f;
}
inline int LightningIndex(int tier,int variant) {
    return (tier<0?0:(tier>5?5:tier))*3+(variant<0?0:(variant>2?2:variant));
}
inline bool FullSet10(const int levels[4]) {
    for(int i=0;i<4;++i)if(levels[i]!=10)return false;
    return true;
}
}
#endif
