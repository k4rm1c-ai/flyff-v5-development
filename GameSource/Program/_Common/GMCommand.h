#pragma once
#include "ar.h"
#include <float.h>

// Server-only GM operation correlation. No V15 permission constants or gameplay
// systems are imported. Handoff is the World-side revision (Core bound = +1).
namespace GMCommand
{
    enum Kind { SUMMON=1, TELEPORT=2, MODE=3, KICK=4 };
    enum Status { RESULT_SUCCESS=0, NOT_FOUND=1, OFFLINE=2, UNAVAILABLE=3,
                  QUEUE_REJECTED=4, SUPERSEDED=5, FAILED=6, STALE=7, REQUESTED=8 };
    struct Context
    {
        BYTE kind; __int64 request;
        u_long operatorId; DWORD operatorAuth; __int64 operatorSession; DWORD operatorHandoff;
        u_long subjectId; DWORD subjectAuth; __int64 subjectSession; DWORD subjectHandoff;
        DWORD world; u_long multi; D3DXVECTOR3 destination;
        Context() { Clear(); }
        void Clear()
        {
            kind=0; request=0; operatorId=operatorAuth=operatorHandoff=0; operatorSession=0;
            subjectId=subjectAuth=subjectHandoff=0; subjectSession=0;
            world=multi=0; destination=D3DXVECTOR3(0,0,0);
        }
    };
    inline BOOL Finite(float n) { return n==n && n>=-FLT_MAX && n<=FLT_MAX; }
    inline BOOL Valid(const Context& c, BOOL allowLocal=FALSE)
    {
        if (c.kind<SUMMON || c.kind>KICK || c.operatorId==0 || c.operatorId==0xffffffff ||
            c.subjectId==0 || c.subjectId==0xffffffff || c.request<0) return FALSE;
        if (!allowLocal || c.request!=0)
            if (c.request<=0 || c.operatorSession<=0 || !c.operatorHandoff ||
                c.subjectSession<=0 || !c.subjectHandoff) return FALSE;
        if (c.kind==SUMMON || c.kind==TELEPORT)
            if (c.world==0 || c.world==0xffffffff || !Finite(c.destination.x) ||
                !Finite(c.destination.y) || !Finite(c.destination.z)) return FALSE;
        return TRUE;
    }
    inline void Write(CAr& ar,const Context& c)
    {
        ar << c.kind << c.request << c.operatorId << c.operatorAuth << c.operatorSession
           << c.operatorHandoff << c.subjectId << c.subjectAuth << c.subjectSession
           << c.subjectHandoff << c.world << c.multi << c.destination;
    }
    inline BOOL Read(CAr& ar,Context& c,BOOL allowLocal=FALSE)
    {
        ar >> c.kind >> c.request >> c.operatorId >> c.operatorAuth >> c.operatorSession
           >> c.operatorHandoff >> c.subjectId >> c.subjectAuth >> c.subjectSession
           >> c.subjectHandoff >> c.world >> c.multi >> c.destination;
        return !ar.IsOverrun() && Valid(c,allowLocal);
    }
    inline BOOL Same(const Context& a,const Context& b)
    {
        return a.kind==b.kind && a.request==b.request && a.operatorId==b.operatorId &&
            a.operatorAuth==b.operatorAuth && a.operatorSession==b.operatorSession &&
            a.operatorHandoff==b.operatorHandoff && a.subjectId==b.subjectId &&
            a.subjectAuth==b.subjectAuth && a.subjectSession==b.subjectSession &&
            a.subjectHandoff==b.subjectHandoff && a.world==b.world && a.multi==b.multi &&
            a.destination.x==b.destination.x && a.destination.y==b.destination.y &&
            a.destination.z==b.destination.z;
    }
}
