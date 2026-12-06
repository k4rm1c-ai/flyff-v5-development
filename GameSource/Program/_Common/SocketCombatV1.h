#pragma once
#include <limits.h>
namespace SocketCombatV1 {
inline double Factor(int percent) { return percent < -100 ? 0.0 : (100.0+percent)/100.0; }
inline int ScalePositive(int value,int percent) {
    if(value<=0 || !percent)return value;
    if(percent<=-100)return 0;
    const long long out=(long long)value*(100LL+percent)/100;
    return out>INT_MAX?INT_MAX:(int)out;
}
inline int CastingTime(int frames,int percent) {
    if(frames<=0 || !percent)return frames;
    if(percent>=100)return 1;
    long long out=(long long)frames-((long long)frames*percent)/100;
    return out<1?1:out>INT_MAX?INT_MAX:(int)out;
}
}
