#pragma once
#include <limits.h>
#include <stdint.h>
// Party scroll arithmetic, ported from restored V15/V21 donors.
namespace PartyScrollPortV1 {
enum {Bless=1,ExpUp=2,AllFlags=3};
enum {RangeMode=4,ModeCount=5,RangeLeaseMs=6000,RangeRefreshMs=2000};
inline bool ValidModeDuration(int mode,unsigned duration) {
 return mode>=0&&mode<ModeCount&&duration<=(mode==RangeMode?(unsigned)RangeLeaseMs:(unsigned)INT_MAX);
}
inline unsigned RangeRemaining(unsigned duration,uint32_t observed,uint32_t now) {
 if(!duration||duration>RangeLeaseMs)return 0;
 const uint32_t elapsed=now-observed;
 return elapsed<duration?duration-elapsed:0;
}
inline bool RangeReport(unsigned duration,int point,bool stack) {
 return point==0&&!stack&&(duration==0||duration==RangeLeaseMs);
}
inline bool SkillArea(bool range,bool localLeader,bool nearby) {
 return range||(localLeader&&nearby);
}
inline int RecoveryPercent(bool allowed,bool assistLeader) {
 return allowed?(assistLeader?180:150):100;
}
inline bool ValidFlags(unsigned flags){return (flags&~(unsigned)AllFlags)==0;}
inline int ScaleExp(int base,unsigned flags){
    if(base<=0||!ValidFlags(flags))return base;
    long long value=base;
    if(flags&Bless)value*=2;
    if(flags&ExpUp)value=value*3/2;
    return value>INT_MAX?INT_MAX:(int)value;
}
inline int AddExp(int current,int award){
    if(current<0||award<0)return current;
    const long long total=(long long)current+award;
    return total>INT_MAX?INT_MAX:(int)total;
}
inline bool ExtendMode(int current,unsigned duration,bool stack,int& result){
    if(current<0||duration==0||duration>(unsigned)INT_MAX)return false;
    if(current && !stack)return false;
    const long long next=(long long)current+duration;
    if(next>INT_MAX)return false;
    result=(int)next;return true;
}
}
