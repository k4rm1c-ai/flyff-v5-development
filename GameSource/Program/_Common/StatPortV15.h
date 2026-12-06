#pragma once
#include <limits.h>
#include <limits>
// V15 bonus arithmetic on the existing V5 base formulas.
// No V5 IDs or zero-bonus calculations are changed.
namespace StatPortV15 {
inline int ClampInt(long long n) { return n>INT_MAX?INT_MAX:n<INT_MIN?INT_MIN:(int)n; }
inline int Add(int a,int b) {return ClampInt((long long)a+b);}
inline int PercentOf(int base,int percent) {return ClampInt((long long)base*percent/100);}
inline int Scale(int base,int percent) {
    if(!percent || base<=0)return base;
    const long long factor=100LL+percent;
    return factor<=0?0:ClampInt((long long)base*factor/100);
}
inline double Factor(long long percent) {return percent<=-100?0.0:(100.0+percent)/100.0;}
inline int Cost(int base,int reduction) {
    if(base<=0 || reduction>=100)return 0;
    return ClampInt((long long)base-(long long)base*reduction/100);
}
inline int Reduce(int value,int reduction) {
    if(value<=0)return value;
    return Cost(value,reduction);
}
inline int Recovery(int base,int maximum,int percent) {
    return Add(base,PercentOf(maximum,percent));
}
inline int Credit(int current,int maximum,int amount) {
    if(amount<=0 || current>=maximum)return 0;
    const long long room=(long long)maximum-current;
    return amount>room?(int)room:amount;
}
template<class T> T Experience(T base,int percent) {
    if(base<=0 || percent<=0)return base;
    const T limit=(std::numeric_limits<T>::max)();
    const unsigned long long factor=100ULL+(unsigned)percent;
    const unsigned long long q=(unsigned long long)base/100,rem=(unsigned long long)base%100;
    const unsigned long long max=(unsigned long long)limit;
    if(q>max/factor)return limit;
    const unsigned long long major=q*factor,tail=rem*factor/100;
    return tail>max-major?limit:(T)(major+tail);
}
// V15 effective skill levels: keep unlearned skills locked, bound active bonuses.
inline int EffectiveSkillLevel(int learned,int maximum,int adjustment,bool hasOverride,int overrideLevel) {
    if(learned<=0)return 0;
    if(!adjustment && !hasOverride)return learned;
    if(maximum<=0)return 0;
    const long long requested=hasOverride?(long long)overrideLevel:(long long)learned+adjustment;
    return requested<=0?0:requested>maximum?maximum:(int)requested;
}
inline int DispelLimit(int count,int capacity) {
    if(capacity<=0)return 0;
    if(count==-1 || count>capacity)return capacity;
    return count>0?count:0;
}
inline int DropLoops(int base,int extra) {
    if(extra<=0)return base;
    // Preserve native V5 loop count, bound extreme new item values.
    const long long total=(long long)base+extra;
    return total>16?16:(int)total;
}
}
