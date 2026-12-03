#ifndef JOB_SCROLL_REFUND148_H
#define JOB_SCROLL_REFUND148_H
#include <stdint.h>
namespace JobScrollRefund148 {
template<typename T> inline bool FitsSqlInt(T value) {
    return static_cast<uint64_t>(value)<=INT32_MAX;
}
template<typename T> inline bool Add(T& total,T units,T cost) {
    if(!FitsSqlInt(total))return false;
    const uint64_t term=static_cast<uint64_t>(units)*cost;
    if(term>static_cast<uint64_t>(INT32_MAX)-total)return false;
    total+=static_cast<T>(term);
    return true;
}
}
#endif
