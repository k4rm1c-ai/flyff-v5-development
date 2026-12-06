#pragma once
#include <stdint.h>
#include <limits>
namespace ScrollPortV1 {
enum { AmpSlots=5,AmpDurationSeconds=3600 };
template<class T> int FreeAmpSlot(const T* timers) {
    for(int i=0;i<AmpSlots;++i)if(!timers[i])return i;
    return -1;
}
template<class T> int ActiveAmpSlots(const T* timers) {
    int count=0;for(int i=0;i<AmpSlots;++i)if(timers[i]>0&&timers[i]<=AmpDurationSeconds)++count;
    return count;
}
inline double ExpFactor(int n){return n>=0&&n<=AmpSlots?1.0+n*.5:1.0;}
template<class T> T ScaleIntegerExp(T base,int count) {
    if(base<=0||count<=0||count>AmpSlots)return base;
    const T limit=(std::numeric_limits<T>::max)();
    // Compute floor(base * (2+count) / 2) without intermediate overflow.
    const T half=base/2,tail=(base%2)*count/2;
    if(half>(limit-base)/count)return limit;
    const T bonus=half*count;
    if(tail>limit-base-bonus)return limit;
    return base+bonus+tail;
}
// Preserve existing ES arithmetic; EM contributes two half-units.
inline int CombinedHalfUnits(int es,int em) {
    return es>=0&&es<=AmpSlots&&em>=0&&em<=AmpSlots ? es+2*em : 0;
}
inline double CombinedExpFactor(int es,int em) {
    return 1.0+CombinedHalfUnits(es,em)*.5;
}
template<class T> T ScaleCombinedIntegerExp(T base,int es,int em) {
    const int units=CombinedHalfUnits(es,em);
    if(base<=0||!units)return base;
    const T limit=(std::numeric_limits<T>::max)();
    const T half=base/2,tail=(base%2)*units/2;
    if(half>(limit-base)/units)return limit;
    const T bonus=half*units;
    if(tail>limit-base-bonus)return limit;
    return base+bonus+tail;
}
inline bool Element(int n){return n>=1&&n<=5;}
inline bool CanChange(int oldElement,int desired,int upgrade,bool equipped,bool kindAllowed,bool temporary){
    return equipped&&kindAllowed&&!temporary&&Element(oldElement)&&Element(desired)&&oldElement!=desired&&upgrade>=1&&upgrade<=10;
}
inline const char* ElementName(int n){
    static const char* names[]={"None","Fire","Water","Electric","Wind","Earth"};
    return n>=0&&n<=5?names[n]:"Invalid";
}
// Legacy V5 resistance calculation, shared by the client and server when
// an equipped armor item changes element. Do not reapply socket/set buffs.
struct Resist {int value[6];};
inline Resist ArmorResist(int element,int level,bool thailand){
    Resist out={};
    if(!Element(element)||level<1||level>10)return out;
    // Exact native cycle FIRE->WATER->ELECTRIC->EARTH->WIND->FIRE.
    static const int weak[]={0,2,3,5,1,4};
    static const int strong[]={0,4,1,2,5,3};
    if(thailand){
        float v=(float(level)+1.2f)*(.7f+float(level)*.01f);
        const int n=(int)(v*v);
        out.value[element]=n;out.value[weak[element]]=-n/2;out.value[strong[element]]=n/2;
    }else{
        out.value[weak[element]]=-level*2;out.value[strong[element]]=level*2;
    }
    return out;
}
}
