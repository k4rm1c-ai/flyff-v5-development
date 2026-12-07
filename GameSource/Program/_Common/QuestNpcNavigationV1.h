#ifndef FV5_QUEST_NPC_NAVIGATION_V1_H
#define FV5_QUEST_NPC_NAVIGATION_V1_H
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <vector>
#include <cmath>
namespace QuestNpcNavigationV1 {
struct Location {const char* key;uint32_t world;float x,y,z;const char* town;};
#include "QuestNpcLocationDataV1.inl"
inline unsigned char Fold(unsigned char c){return c>='A'&&c<='Z'?c+('a'-'A'):c;}
inline bool SameKey(const char* a,const char* b){
    if(!a||!b)return false;
    while(*a&&*b)if(Fold((unsigned char)*a++)!=Fold((unsigned char)*b++))return false;
    return !*a&&!*b;
}
inline std::vector<const Location*> Find(const char* key){
    std::vector<const Location*> out;
    if(!key||!*key)return out;
    for(const auto& row:kLocations)if(SameKey(row.key,key))out.push_back(&row);
    return out;
}
inline bool HitSpan(int offset,int begin,int count){return offset>=0&&begin>=0&&count>0&&offset>=begin&&offset-begin<count;}
struct Marker {
    uint32_t owner;const Location* location;std::string name;
    Marker():owner(0),location(nullptr){}
    void Clear(){owner=0;location=nullptr;name.clear();}
    bool Toggle(uint32_t player,const Location* target,const char* label){
        if(!player||!target||!label||!*label)return false;
        if(owner==player&&location==target){Clear();return false;}
        owner=player;location=target;name=label;return true;
    }
    bool For(uint32_t player)const{return player&&owner==player&&location;}
};
// Persistent only within the client session. No packet, teleport, or quest mutation.
inline Marker& Selected(){static Marker marker;return marker;}
// A 750 ms cycle: 500 ms visible, 250 ms dark. No rapid strobe.
inline bool MarkerVisible(uint32_t tick){return tick%750u<500u;}
struct ScreenPoint {double x,y;bool onMap;};
inline bool Project(double dx,double dz,double fx,double fy,double cx,double cy,
                    double left,double top,double right,double bottom,ScreenPoint& out){
    if(!std::isfinite(dx)||!std::isfinite(dz)||!std::isfinite(fx)||!std::isfinite(fy)||
       fx<=0||fy<=0||left>=right||top>=bottom||cx<left||cx>right||cy<top||cy>bottom)return false;
    const double x=dx*fx,y=-dz*fy;
    if(!std::isfinite(x)||!std::isfinite(y))return false;
    double scale=1.0;
    if(x>right-cx)scale=(right-cx)/x;
    else if(x<left-cx)scale=(left-cx)/x;
    if(y>bottom-cy){double s=(bottom-cy)/y;if(s<scale)scale=s;}
    else if(y<top-cy){double s=(top-cy)/y;if(s<scale)scale=s;}
    out={cx+x*scale,cy+y*scale,scale>=1.0};return true;
}
}
#endif
