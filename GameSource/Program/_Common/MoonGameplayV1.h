#pragma once
#include <stdint.h>
namespace MoonGameplayV1 {
inline int Percent(int kind){return kind==1?75:kind==2?50:100;}
inline int SpawnFactor(int kind){return kind==1?2:kind==2?3:1;}
inline int MaxHp(int base,int kind){
 if(base<=0||!kind)return base;
 const int hp=int((int64_t)base*Percent(kind)/100);
 return hp>0?hp:1;
}
inline int RelativeHp(int hp,int oldMax,int newMax){
 if(hp<=0||newMax<=0)return 0;
 if(oldMax<=0||hp>=oldMax)return newMax;
 const int v=(int)((int64_t)hp*newMax/oldMax);
 return v<1?1:(v>newMax?newMax:v);
}
inline int AdvanceRespawn(int remaining,int kind){
 const int f=SpawnFactor(kind);
 return remaining<f?-1:remaining-f;
}
// One randomized Blue OR Super event per day, shared by all three channels.
inline unsigned Mix(unsigned n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;return n^(n>>16);}
struct Window {int start,duration,kind;};
inline Window Daily(unsigned day,int slot=0){
    if(slot!=0)return {0,0,0};
    const int duration=60+(int)(Mix(day^0x85ebca6bu)%121u);
    const int start=(int)(Mix(day^0x9e3779b9u)%(1441u-(unsigned)duration));
    return {start,duration,1+(int)(Mix(day^0xc2b2ae35u)%2u)};
}
}
