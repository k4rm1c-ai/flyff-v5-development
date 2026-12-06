#ifndef FV5_WORLD_SAVE_DETACHED_ROUTE_V1_H
#define FV5_WORLD_SAVE_DETACHED_ROUTE_V1_H
#include <stdint.h>
namespace WorldSaveDetachedRouteV1 {
// The detached endpoint is retained exclusively for DB result matching.
static const uint32_t Unknown=UINT32_MAX;
struct Route {uint32_t cache,user;};
inline Route Detached(){Route r={Unknown,Unknown};return r;}
inline bool Live(Route r){
 return r.cache!=0&&r.user!=0&&r.cache!=Unknown&&r.user!=Unknown;
}
inline bool IsDetached(Route r){return r.cache==Unknown&&r.user==Unknown;}
inline bool Same(Route a,Route b){return a.cache==b.cache&&a.user==b.user;}
inline bool Remember(Route current,Route& retired){
 if(!Live(current))return false;
 if(!IsDetached(retired))return Same(current,retired);
 retired=current;return true;
}
inline bool Matches(uint32_t owner,uint64_t nonce,Route current,Route retired,
                    uint32_t resultOwner,uint64_t resultNonce,Route received){
 if(!owner||owner==Unknown||owner!=resultOwner||!nonce||nonce!=resultNonce)return false;
 if(Live(current))return Same(current,received);
 if(!IsDetached(current))return false;
 return IsDetached(received)||(Live(retired)&&Same(retired,received));
}
}
#endif
