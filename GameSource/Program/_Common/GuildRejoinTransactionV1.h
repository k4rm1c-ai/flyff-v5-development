#pragma once
#include <stdint.h>
#include <string.h>
#include "WorldAttachmentV1.h"
#include "ExpBoxProtocol125.h"

namespace GuildRejoinTransactionV1 {
// Activation requires the coordinated item definition, inventory reservation,
// immutable FVS2 save admission, SQL guard, and authenticated Core publication.
// A transport receipt, timeout or client packet alone can never clear cooldown.
static constexpr bool ItemRouteEnabled=true; // Matched Original beta candidate; SQL preflight required.
enum { ScrollItem=26203, PhysicalSlots=119, DateLength=12, MaxCount=99 };
inline bool ValidId(const uint8_t id[16]) {
    if(!id)return false;
    for(unsigned i=0;i<16;++i)if(id[i])return true;
    return false;
}
inline unsigned Number(const char* s,unsigned n) {
    unsigned v=0;for(unsigned i=0;i<n;++i)v=v*10+(unsigned)(s[i]-'0');
    return v;
}
inline bool Minute(const char (&s)[DateLength+1]) {
    if(s[DateLength])return false;
    for(unsigned i=0;i<DateLength;++i)if(s[i]<'0'||s[i]>'9')return false;
    const unsigned y=Number(s,4),m=Number(s+4,2),d=Number(s+6,2);
    const unsigned hour=Number(s+8,2),minute=Number(s+10,2);
    if(y<2000||m<1||m>12||d<1||hour>23||minute>59)return false;
    const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    const bool leap=y%4==0&&(y%100!=0||y%400==0);
    return d<=days[m-1]+(m==2&&leap?1:0);
}
inline bool Active(const char (&expiry)[DateLength+1],const char (&now)[DateLength+1]){
    return Minute(expiry)&&Minute(now)&&memcmp(expiry,now,DateLength)>0;
}
struct Request {
    uint8_t operation[16];
    uint32_t owner,server,slot,item,serial,count;
    uint64_t expectedRevision,saveNonce;
    WorldAttachmentV1::Identity route;
    char expiry[DateLength+1];
};
inline bool Valid(const Request& q){
    return ValidId(q.operation)&&q.owner>0&&q.owner<=999999&&q.server>=1&&q.server<=99&&
        q.slot<PhysicalSlots&&q.item==ScrollItem&&q.serial>0&&q.count>=1&&q.count<=MaxCount&&
        q.expectedRevision<0x7ffffffffffffffeULL&&q.saveNonce&&
        WorldAttachmentV1::Valid(q.route)&&Minute(q.expiry);
}
inline bool Same(const Request& a,const Request& b){
    return Valid(a)&&Valid(b)&&!memcmp(a.operation,b.operation,16)&&
        a.owner==b.owner&&a.server==b.server&&a.slot==b.slot&&a.item==b.item&&
        a.serial==b.serial&&a.count==b.count&&a.expectedRevision==b.expectedRevision&&
        a.saveNonce==b.saveNonce&&WorldAttachmentV1::Matches(a.route,b.route,true)&&
        !memcmp(a.expiry,b.expiry,DateLength+1);
}
#pragma pack(push,1)
struct SaveTag {
    uint32_t magic;
    uint16_t version,bytes;
    uint32_t owner,server,slot,item,serial,count;
    uint64_t revision,nonce;
    uint8_t operation[16];
    char expiry[DateLength+1];
};
#pragma pack(pop)
static_assert(sizeof(SaveTag)==77,"Guild Rejoin fixed save trailer");
static constexpr uint32_t SaveMagic=0x31524a47u; // GJR1
inline SaveTag Tag(const Request& q){
    SaveTag t={};t.magic=SaveMagic;t.version=1;t.bytes=sizeof(t);
    t.owner=q.owner;t.server=q.server;t.slot=q.slot;t.item=q.item;t.serial=q.serial;
    t.count=q.count;t.revision=q.expectedRevision;t.nonce=q.saveNonce;
    memcpy(t.operation,q.operation,16);memcpy(t.expiry,q.expiry,DateLength+1);return t;
}
inline bool Valid(const SaveTag& t){
    return t.magic==SaveMagic&&t.version==1&&t.bytes==sizeof(t)&&
        ValidId(t.operation)&&t.owner&&t.owner<=999999&&t.server>=1&&t.server<=99&&
        t.slot<PhysicalSlots&&t.item==ScrollItem&&t.serial&&t.count>=1&&t.count<=MaxCount&&
        t.revision<0x7ffffffffffffffeULL&&t.nonce&&Minute(t.expiry);
}
#ifdef __FV5_SAVE_PAIR179
inline bool Bound(const SaveTag& t,const ExpBox125::SaveEnvelope& e,unsigned server){
    return Valid(t)&&ExpBox125::Valid(e)&&t.server==server&&t.owner==e.owner&&
        t.revision==e.revision&&t.nonce==e.sessionId&&!memcmp(t.operation,e.saveId,16);
}
#endif
struct Inventory {uint32_t slot,item,serial,count;bool present,usable,equipped;};
inline bool ExactBefore(const SaveTag& t,const Inventory& i){
    return Valid(t)&&i.present&&i.usable&&!i.equipped&&i.slot==t.slot&&
        i.item==t.item&&i.serial==t.serial&&i.count==t.count;
}
inline bool ExactBefore(const Request& q,const Inventory& i){
    return Valid(q)&&i.present&&i.usable&&!i.equipped&&i.slot==q.slot&&
        i.item==q.item&&i.serial==q.serial&&i.count==q.count;
}
inline bool ExactAfter(const Request& q,const Inventory& i){
    if(!Valid(q)||i.slot!=q.slot)return false;
    if(q.count==1)return !i.present&&!i.item&&!i.serial&&!i.count;
    return i.present&&i.usable&&!i.equipped&&i.item==q.item&&i.serial==q.serial&&i.count==q.count-1;
}
inline bool CanPrepare(const Request& q,const Inventory& i,const WorldAttachmentV1::Identity& route,
    bool endpoint,bool guildless,bool fencedBaseline,bool ready,bool conflict,
    const char (&currentExpiry)[DateLength+1],const char (&now)[DateLength+1]){
    return guildless&&fencedBaseline&&ready&&!conflict&&ExactBefore(q,i)&&
        WorldAttachmentV1::Matches(route,q.route,endpoint)&&
        !memcmp(q.expiry,currentExpiry,DateLength+1)&&Active(currentExpiry,now);
}
enum Outcome {Unknown=0,Committed=1,Rejected=2};
struct Receipt {Request request;unsigned outcome;uint64_t revision;};
inline bool ValidReceipt(const Request& q,const Receipt& receipt){
    return Same(q,receipt.request)&&
        ((receipt.outcome==Committed&&receipt.revision==q.expectedRevision+1)||
         (receipt.outcome==Rejected&&receipt.revision==q.expectedRevision));
}
enum State {Empty,Prepared,Submitted,CommitKnown,RejectKnown,Applied,Released,ReloadRequired};
class Reservation {
    Request q_;State state_;
public:
    Reservation():q_{},state_(Empty){}
    State Get()const{return state_;}
    bool Prepare(const Request& q,const Inventory& i,const WorldAttachmentV1::Identity& route,
        bool endpoint,bool guildless,bool baseline,bool ready,bool conflict,
        const char (&expiry)[DateLength+1],const char (&now)[DateLength+1]){
        if(state_!=Empty||!CanPrepare(q,i,route,endpoint,guildless,baseline,ready,conflict,expiry,now))return false;
        q_=q;state_=Prepared;return true;
    }
    bool Submit(){if(state_!=Prepared)return false;state_=Submitted;return true;}
    bool CancelUnsent(){if(state_!=Prepared)return false;state_=Released;return true;}
    bool BlocksOwnerSave()const{
        return state_==Prepared||state_==Submitted||state_==CommitKnown||
            state_==RejectKnown||state_==ReloadRequired;
    }
    bool Accept(const Receipt& receipt,bool durableProof){
        if(!durableProof||state_!=Submitted||!ValidReceipt(q_,receipt))return false;
        state_=receipt.outcome==Committed?CommitKnown:RejectKnown;return true;
    }
    bool CanApply(const Inventory& i,const WorldAttachmentV1::Identity& route,bool endpoint,
        bool guildless,const char (&expiry)[DateLength+1]){
        if(state_!=CommitKnown)return false;
        if(!guildless||memcmp(q_.expiry,expiry,DateLength+1)||
            !WorldAttachmentV1::Matches(route,q_.route,endpoint)||!ExactBefore(q_,i)){
            state_=ReloadRequired;return false;
        }
        return true;
    }
    // Caller holds the authenticated owner lock for CanApply, exact decrement,
    // and cooldown publication. If the resident state changed, reload from DB.
    bool CompleteApplied(const Inventory& i,const WorldAttachmentV1::Identity& route,bool endpoint,
        bool cooldownCleared){
        if(state_!=CommitKnown)return false;
        if(!cooldownCleared||!WorldAttachmentV1::Matches(route,q_.route,endpoint)||!ExactAfter(q_,i)){
            state_=ReloadRequired;return false;
        }
        state_=Applied;return true;
    }
    bool CompleteRejected(const Inventory& i,const WorldAttachmentV1::Identity& route,bool endpoint){
        if(state_!=RejectKnown)return false;
        if(!WorldAttachmentV1::Matches(route,q_.route,endpoint)||!ExactBefore(q_,i)){
            state_=ReloadRequired;return false;
        }
        state_=Released;return true;
    }
    bool RecoverByReload(bool authoritativeSnapshot,bool previousOwnerRetired){
        if(state_!=ReloadRequired||!authoritativeSnapshot||!previousOwnerRetired)return false;
        state_=Released;return true;
    }
};
// Core must compare the exact prior cooldown and route before publishing a
// durable reset. Never clear a new leave penalty using an old receipt.
inline bool CanPublish(const Request& q,const WorldAttachmentV1::Identity& route,bool endpoint,
    bool guildless,const char (&expiry)[DateLength+1],bool durableProof){
    return durableProof&&guildless&&Valid(q)&&WorldAttachmentV1::Matches(route,q.route,endpoint)&&
        !memcmp(q.expiry,expiry,DateLength+1);
}
}
