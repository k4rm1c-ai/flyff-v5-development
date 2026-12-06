#ifndef V5_PK_GROUND_WIRE_160_H
#define V5_PK_GROUND_WIRE_160_H
#include <float.h>
#include "../../_Common/SocketPayloadV3.h"
namespace PkGroundWire160 {
static const DWORD kMaxItemPayload=16384;
static const DWORD kMaxSnapshot=524288;
struct Drop {
 BYTE eventId[16],saveId[16]; DWORD ownerId;
 ULONGLONG expectedRevision,sessionId,expBefore,expAfter;
 DWORD itemId,itemSerial,slot; BYTE payloadVersion; const BYTE* itemPayload; DWORD itemPayloadLen;
 BYTE socketCount; DWORD cards[SocketPayloadV3::Physical]; DWORD worldId,layer; float x,y,z;
 __int64 createdUnixMs,expiresUnixMs; const BYTE* ownerSnapshot; DWORD ownerSnapshotLen;
};
struct Claim {
 BYTE eventId[16],claimId[16]; DWORD claimantId; ULONGLONG expectedRevision,sessionId;
 BYTE payloadSha256[32]; const BYTE* groundItemPayload; DWORD groundItemPayloadLen;
 const BYTE* recipientSnapshot; DWORD recipientSnapshotLen;
};
inline bool HasId(const BYTE* id,int n){for(int i=0;i<n;++i)if(id[i])return true;return false;}
inline bool Validate(const Drop& d){
 if(!HasId(d.eventId,16)||!HasId(d.saveId,16)||!d.ownerId||!d.sessionId||
    d.expAfter<d.expBefore||d.expAfter>0x7fffffffffffffffULL||
    !d.itemId||d.expectedRevision>0x7fffffffffffffffULL||!d.itemPayload||
    !d.itemPayloadLen||d.itemPayloadLen>kMaxItemPayload||!d.ownerSnapshot||
    !d.ownerSnapshotLen||d.ownerSnapshotLen>kMaxSnapshot||
    !SocketPayloadV3::Valid(d.payloadVersion,d.socketCount,d.cards,SocketPayloadV3::Physical)||
    !d.worldId||!_finite(d.x)||!_finite(d.y)||!_finite(d.z)||d.createdUnixMs<0||
    d.expiresUnixMs<=d.createdUnixMs||d.expiresUnixMs-d.createdUnixMs>600000)return false;
 return true;
}
inline bool Validate(const Claim& c){
 return HasId(c.eventId,16) && HasId(c.claimId,16) && HasId(c.payloadSha256,32) &&
        c.claimantId!=0 && c.sessionId!=0 && c.expectedRevision<=0x7fffffffffffffffULL &&
        c.groundItemPayload && c.groundItemPayloadLen>0 && c.groundItemPayloadLen<=kMaxItemPayload &&
        c.recipientSnapshot && c.recipientSnapshotLen>0 && c.recipientSnapshotLen<=kMaxSnapshot;
}
inline bool WriteDrop(CAr& ar,const Drop& d){
 if(!Validate(d))return false;
 ar.Write(d.eventId,16); ar.Write(d.saveId,16);ar<<d.ownerId;
 ar.Write(&d.expectedRevision,8);ar.Write(&d.sessionId,8);
 ar.Write(&d.expBefore,8);ar.Write(&d.expAfter,8);
 ar << d.itemId << d.itemSerial << d.slot << d.payloadVersion << d.itemPayloadLen;
 ar.Write(d.itemPayload,d.itemPayloadLen); ar << d.socketCount;
 for(int i=0;i<SocketPayloadV3::WireCards(d.payloadVersion);++i)ar << d.cards[i];
 ar << d.worldId << d.layer << d.x << d.y << d.z;
 ar.Write(&d.createdUnixMs,8); ar.Write(&d.expiresUnixMs,8);
 ar << d.ownerSnapshotLen; ar.Write(d.ownerSnapshot,d.ownerSnapshotLen); return true;
}
inline bool WriteClaim(CAr& ar,const Claim& c){
 if(!Validate(c))return false;
 ar.Write(c.eventId,16); ar.Write(c.claimId,16); ar << c.claimantId;
 ar.Write(&c.expectedRevision,8); ar.Write(&c.sessionId,8); ar.Write(c.payloadSha256,32);
 ar << c.groundItemPayloadLen; ar.Write(c.groundItemPayload,c.groundItemPayloadLen);
 ar << c.recipientSnapshotLen; ar.Write(c.recipientSnapshot,c.recipientSnapshotLen); return true;
}
}
#endif
