#ifndef FV5_EXP_BOX_CHANNEL_V1_H
#define FV5_EXP_BOX_CHANNEL_V1_H
#include <stdint.h>
namespace ExpBoxChannelV1 {
// Native World registration key, not a Neuz client field or transient DPID.
inline bool Valid(uint32_t key) { return key>0 && key<=65535u; }
inline bool Same(uint32_t origin,uint32_t current) {
    return Valid(origin) && Valid(current) && origin==current;
}
}
#endif
