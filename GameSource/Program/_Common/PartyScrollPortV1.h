#pragma once
#include <limits.h>
// Party scroll arithmetic, ported from restored V15/V21 donors.
namespace PartyScrollPortV1 {
enum {Bless=1,ExpUp=2,AllFlags=3};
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
