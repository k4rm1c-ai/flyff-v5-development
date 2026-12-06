#ifndef V5_PK_GROUND_WIRE_161_H
#define V5_PK_GROUND_WIRE_161_H
#include <vector>
#include <float.h>
#include "../../_Common/SocketPayloadV3.h"
namespace PkGroundWire161 {
static const DWORD MAX_ITEM=16384,MAX_SNAPSHOT=524288;
struct Drop {
 BYTE eventId[16],saveId[16];DWORD ownerId;
 ULONGLONG expectedRevision,sessionId,expBefore,expAfter;
 DWORD itemId,itemSerial,slot;BYTE payloadVersion;std::vector<BYTE> item;
 BYTE socketCount;DWORD cards[SocketPayloadV3::Physical];DWORD worldId,layer;float x,y,z;
 __int64 createdUnixMs,expiresUnixMs;std::vector<BYTE> ownerSnapshot;
};
struct Claim {
 BYTE eventId[16],claimId[16];DWORD claimantId;ULONGLONG expectedRevision,sessionId;
 BYTE payloadSha256[32];std::vector<BYTE> item,recipientSnapshot;
};
inline BOOL HasId(const BYTE* id,int n) {for(int i=0;i<n;++i)if(id[i])return TRUE;return FALSE;}
inline BOOL ReadBounded(CAr& ar,std::vector<BYTE>& dst,DWORD max) {
 DWORD n=0;ar>>n;
 if(ar.IsOverrun() || n==0 || n>max || ar.GetRemaining()<n)return FALSE;
 dst.resize(n);ar.Read(&dst[0],n);return !ar.IsOverrun();
}
inline BOOL Read(CAr& ar,Drop& d) {
 ar.Read(d.eventId,16);ar.Read(d.saveId,16);ar>>d.ownerId;
 ar.Read(&d.expectedRevision,8);ar.Read(&d.sessionId,8);
 ar.Read(&d.expBefore,8);ar.Read(&d.expAfter,8);
 ar>>d.itemId>>d.itemSerial>>d.slot>>d.payloadVersion;
 if(ar.IsOverrun() || !ReadBounded(ar,d.item,MAX_ITEM))return FALSE;
 ar>>d.socketCount;
 const int fields=SocketPayloadV3::WireCards(d.payloadVersion);
 if(ar.IsOverrun() || !fields)return FALSE;
 memset(d.cards,0,sizeof(d.cards));
 for(int i=0;i<fields;++i)ar>>d.cards[i];
 ar>>d.worldId>>d.layer>>d.x>>d.y>>d.z;
 ar.Read(&d.createdUnixMs,8);ar.Read(&d.expiresUnixMs,8);
 if(ar.IsOverrun() || !ReadBounded(ar,d.ownerSnapshot,MAX_SNAPSHOT))return FALSE;
 if(ar.IsOverrun() || ar.GetRemaining()!=0 || !HasId(d.eventId,16) ||
    !HasId(d.saveId,16)||!d.ownerId||!d.sessionId||
    d.expAfter<d.expBefore||d.expAfter>0x7fffffffffffffffULL||!d.itemId ||
    d.expectedRevision>0x7fffffffffffffffULL ||
    !SocketPayloadV3::Valid(d.payloadVersion,d.socketCount,d.cards,SocketPayloadV3::Physical) ||
    !d.worldId || !_finite(d.x)||!_finite(d.y)||!_finite(d.z)||d.createdUnixMs<0||
    d.expiresUnixMs<=d.createdUnixMs || d.expiresUnixMs-d.createdUnixMs>600000)return FALSE;
 return TRUE;
}
inline BOOL Read(CAr& ar,Claim& c) {
 ar.Read(c.eventId,16);ar.Read(c.claimId,16);ar>>c.claimantId;
 ar.Read(&c.expectedRevision,8);ar.Read(&c.sessionId,8);ar.Read(c.payloadSha256,32);
 if(ar.IsOverrun() || !ReadBounded(ar,c.item,MAX_ITEM) ||
    !ReadBounded(ar,c.recipientSnapshot,MAX_SNAPSHOT))return FALSE;
 return !ar.IsOverrun() && ar.GetRemaining()==0 && HasId(c.eventId,16)&&HasId(c.claimId,16)&&
        HasId(c.payloadSha256,32)&&c.claimantId&&c.sessionId&&c.expectedRevision<=0x7fffffffffffffffULL;
}
}
#endif
