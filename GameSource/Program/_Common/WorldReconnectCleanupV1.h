#pragma once
#include "WorldAttachmentV1.h"
namespace WorldReconnectCleanupV1 {
inline bool RetireOlder(const WorldAttachmentV1::Identity& resident,
                        const WorldAttachmentV1::Identity& incoming,
                        bool samePlayer,bool sameAccount,bool mappedLive,bool departing) {
    // Only a newer, Core-admitted session for the same character/account
    // may request teardown of a still-live old Cache attachment.
    return samePlayer&&sameAccount&&mappedLive&&!departing&&
           WorldAttachmentV1::Valid(resident)&&WorldAttachmentV1::Valid(incoming)&&
           incoming.generation>resident.generation;
}
enum CacheAction { DestroyExact, EchoExactOld, IgnoreInvalid };
inline CacheAction Teardown(const WorldAttachmentV1::Identity& incoming,
                            const WorldAttachmentV1::Identity& resident,
                            bool exists,bool sameWorld) {
    if(!WorldAttachmentV1::Valid(incoming))return IgnoreInvalid;
    if(exists&&WorldAttachmentV1::Matches(resident,incoming,sameWorld))return DestroyExact;
    // A recycled endpoint must not be kicked. Echo the old full identity
    // to its requesting World; that World validates its own resident.
    return EchoExactOld;
}
}
