#ifndef FV5_PIERCING_RESULT_COUNT_V1_H
#define FV5_PIERCING_RESULT_COUNT_V1_H
#include <stddef.h>
namespace PiercingResultCountV1 {
template<class T,size_t N>
inline int Filled(const T (&cards)[N],int opened)
{
    if(opened<0 || (size_t)opened>N) return 0;
    int filled=0;
    for(int i=0;i<opened;++i) if(cards[i]) ++filled;
    return filled;
}
}
#endif
