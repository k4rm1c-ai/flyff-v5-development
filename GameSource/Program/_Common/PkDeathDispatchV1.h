#ifndef FV5_PK_DEATH_DISPATCH_V1_H
#define FV5_PK_DEATH_DISPATCH_V1_H
#include <stdint.h>
namespace PkDeathDispatchV1 {
// A completed combat death can establish a normal inventory/EXP baseline
// without deciding revival EXP loss. Bind that baseline to its exact save.
struct Baseline {
    uint64_t readyGeneration, pendingGeneration, pendingRevision;
    Baseline():readyGeneration(0),pendingGeneration(0),pendingRevision(0){}
    void MarkReady(uint64_t generation) {
        if(generation)readyGeneration=generation;
    }
    bool CanStage(uint64_t generation,bool awaitingLoss,bool resolved,bool dead)const {
        return generation&&readyGeneration==generation&&awaitingLoss&&!resolved&&dead;
    }
    bool Arm(uint64_t generation,uint64_t revision) {
        if(!generation||readyGeneration!=generation||pendingGeneration)return false;
        pendingGeneration=generation;pendingRevision=revision;return true;
    }
    bool Take(uint64_t generation,uint64_t revision) {
        if(!pendingGeneration||pendingRevision!=revision)return false;
        const bool exact=pendingGeneration==generation;
        pendingGeneration=pendingRevision=0;
        return exact;
    }
};
inline bool DeathSaveAllowed(bool early,bool resolved,bool tagged,bool explicitTag) {
    return !explicitTag&&(early||(resolved&&!tagged));
}
inline bool DispatchAfterBaseline(bool exact,bool success,bool awaitingLoss,bool resolved,
                                  bool dead,bool logout,bool expMatches) {
    return exact&&success&&awaitingLoss&&!resolved&&dead&&!logout&&expMatches;
}
inline bool DeferForRevival(bool resolved,bool awaitingReceipt,bool awaitingCommit,
                            bool pendingClaim,bool finalAck) {
    return resolved||awaitingReceipt||awaitingCommit||pendingClaim||finalAck;
}
}
#endif
