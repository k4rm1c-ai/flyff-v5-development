#ifndef FV5_SESSION_CLEANUP_V1_H
#define FV5_SESSION_CLEANUP_V1_H
#include "LegacyLoginIngressV1.h"
namespace SessionCleanupV1 {
inline bool Matches(uint32_t current,uint32_t incoming) {
 return LegacyLoginIngressV1::ValidKey(current)&&current==incoming;
}
inline bool Routed(uint32_t current,uint32_t incoming,bool routed,uint32_t ownerServer,int sourceServer) {
 return routed&&sourceServer>=0&&ownerServer==static_cast<uint32_t>(sourceServer)&&Matches(current,incoming);
}
inline bool Recipient(uint32_t current,uint32_t incoming,const char* owner,const char* account) {
 return Matches(current,incoming)&&owner&&account&&*owner&&!std::strcmp(owner,account);
}
inline bool CacheAccept(bool present,uint32_t current,uint32_t incoming) {
 return LegacyLoginIngressV1::ValidKey(incoming)&&(!present||Matches(current,incoming));
}
}
#endif
