#ifndef V5_PK_GROUND_STATE_156_H
#define V5_PK_GROUND_STATE_156_H
namespace PkGroundState156 {
enum Phase { NONE=0, DROP_PENDING=1, GROUND_ACTIVE=2, CLAIM_PENDING=3, CLAIMED=4 };
enum Outcome { INVALID=0, APPLIED=1, EXACT_DUPLICATE=2, STALE=3, RETIRED=4 };
struct State {
    Phase phase;
    unsigned long long ownerRevision;
    unsigned long long claimantRevision;
    State() : phase(NONE), ownerRevision(0), claimantRevision(0) {}
};
inline bool BeginDrop(State& s) { if(s.phase!=NONE) return false; s.phase=DROP_PENDING; return true; }
inline bool DropAck(State& s, Outcome outcome, bool sqlCommitted, bool journalRetired,
                    unsigned long long newOwnerRevision) {
    if(s.phase!=DROP_PENDING || !sqlCommitted || !journalRetired) return false;
    if(outcome!=APPLIED && outcome!=EXACT_DUPLICATE) return false;
    s.ownerRevision=newOwnerRevision; s.phase=GROUND_ACTIVE; return true;
}
inline bool BeginClaim(State& s) { if(s.phase!=GROUND_ACTIVE) return false; s.phase=CLAIM_PENDING; return true; }
inline bool ClaimAck(State& s, Outcome outcome, bool sqlCommitted, bool journalRetired,
                     unsigned long long newClaimantRevision) {
    if(s.phase!=CLAIM_PENDING || !sqlCommitted || !journalRetired) return false;
    if(outcome!=APPLIED && outcome!=EXACT_DUPLICATE) return false;
    s.claimantRevision=newClaimantRevision; s.phase=CLAIMED; return true;
}
// A timeout is an unknown outcome. Keep the same event/claim ID and replay it.
inline void ClaimTimeout(State&) {}
inline void DropTimeout(State&) {}
// Only an authoritative no-mutation rejection can release the reservation.
inline void ClaimRejected(State& s) { if(s.phase==CLAIM_PENDING) s.phase=GROUND_ACTIVE; }
inline void DropRejected(State& s) { if(s.phase==DROP_PENDING) s.phase=NONE; }
}
#endif
