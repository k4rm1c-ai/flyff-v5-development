#pragma once
#include "GMCommand.h"

// Cache publishes this state only for its authenticated live session. DPIDs
// belong to Core's World transport; a Cache connection DPID is never copied.
struct CPlayerCommandRoute
{
    DWORD authKey, revision;
    __int64 session, nextRequest, pendingRequest, pendingSession;
    DWORD pendingRevision, requesterRevision;
    u_long pendingTarget;
    DPID owner, pendingOwner;
    // One current GM operation and at most one early commit result per actor.
    GMCommand::Context gmPending;
    BYTE gmStage, gmResult;
    DPID gmExpectedOwner, gmRecipientOwner, gmExpectedCache, gmResultSource;
    DWORD gmCommitHandoff;
    u_long gmFinalWorldKey;
    BOOL gmResultFromCache;
    CPlayerCommandRoute() : nextRequest(0) { BeginSession(0, 0); }
    void BeginSession(DWORD auth, __int64 generation)
    {
        authKey=auth; session=generation; revision=0; owner=DPID_UNKNOWN;
        CancelTeleport(); CancelGM();
    }
    void CancelTeleport()
    {
        pendingRequest=0; pendingSession=0; pendingRevision=0;
        requesterRevision=0; pendingTarget=0; pendingOwner=DPID_UNKNOWN;
    }
    BOOL Bind(DWORD auth, __int64 generation, DWORD sequence, DPID world)
    {
        if (!session || auth!=authKey || generation!=session ||
            !sequence || sequence<=revision ||
            world==DPID_ALLPLAYERS || world==DPID_SERVERPLAYER) return FALSE;
        revision=sequence; owner=world; CancelTeleport(); return TRUE;
    }
    __int64 BeginTeleport(u_long target, const CPlayerCommandRoute& route)
    {
        // A single outstanding request per actor, never an unbounded token map.
        if (nextRequest==0x7fffffffffffffffI64) return 0;
        pendingRequest=++nextRequest; pendingTarget=target;
        pendingSession=route.session; pendingRevision=route.revision;
        pendingOwner=route.owner; requesterRevision=revision;
        return pendingRequest;
    }
    BOOL MatchesTeleport(__int64 token, __int64 actorSession, u_long target,
                         const CPlayerCommandRoute& route, DPID source) const
    {
        return token>0 && token==pendingRequest && actorSession==session &&
            target==pendingTarget && requesterRevision==revision &&
            route.session==pendingSession && route.revision==pendingRevision &&
            source==pendingOwner && source==route.owner &&
            owner!=DPID_UNKNOWN && source!=DPID_UNKNOWN;
    }
    void CancelGM()
    {
        gmPending.Clear(); gmStage=gmResult=0;
        gmExpectedOwner=gmRecipientOwner=gmExpectedCache=gmResultSource=DPID_UNKNOWN;
        gmCommitHandoff=0; gmFinalWorldKey=0; gmResultFromCache=FALSE;
    }
    __int64 NextGMRequest()
    {
        if (nextRequest==0x7fffffffffffffffI64) return 0;
        return ++nextRequest;
    }
    void BeginGM(const GMCommand::Context& context, BYTE stage,
                 DPID expected, DPID recipient, DPID cache)
    {
        CancelTeleport(); CancelGM(); gmPending=context; gmStage=stage;
        gmExpectedOwner=expected; gmRecipientOwner=recipient; gmExpectedCache=cache;
    }
};
