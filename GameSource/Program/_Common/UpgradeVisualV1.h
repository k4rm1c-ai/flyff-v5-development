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
inline int SetAuraTier(const int levels[4]) {
    int tier=10;
    for(int i=0;i<4;++i){if(levels[i]<3||levels[i]>10)return 0;if(levels[i]<tier)tier=levels[i];}
    return tier;
}
inline unsigned SetAuraMask(int tier){
    // Renderer indices: shoulders 0/1, arms 2/3, torso 4/5, hands 6/7,
    // elbows 8/9, feet 10/11, special hands 12/13.
    switch(tier){
    case 3:return 0x0003;
    case 4:return 0x0010;
    case 5:return 0x000f;
    case 6:return 0x030f;
    case 7:return 0x03cf;
    case 8:return 0x23cf;
    case 9:return 0x2fcf;
    case 10:return 0x3fff;
    default:return 0;
    }
}
inline bool FullSet10(const int levels[4]) {
    for(int i=0;i<4;++i)if(levels[i]!=10)return false;
    return true;
}
}
#endif
