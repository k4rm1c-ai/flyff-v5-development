#pragma once
#include <stdint.h>
#include <string.h>
#include "WorldAttachmentV1.h"
#include "GameNamePolicyV1.h"
#include "ExpBoxProtocol125.h"

namespace GuildRenameTransactionV1 {
// This is a contract, not an enabled item handler. Activation requires
// the paired DB projection, fenced save, durable receipt and Core publish.
static constexpr bool ItemRouteEnabled=true; // Matched Original beta candidate; SQL preflight required.
enum { ScrollItem=10463, NameCapacity=48, NameMin=3, NameMax=16, PhysicalSlots=119 };
inline bool Alpha(unsigned char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z');}
inline bool Digit(unsigned char c){return c>='0'&&c<='9';}
inline unsigned Length(const char* name,unsigned limit) {
    if(!name)return limit;
    unsigned n=0;while(n<limit&&name[n])++n;return n;
}
// Conservative English-client policy for the NEW scroll only. Existing
// initial guild naming and permitted GM names are not changed by this rule.
inline bool NewName(const char* name) {
    return GameNamePolicyV1::Valid(name);
}
inline unsigned char Fold(unsigned char c) {return c>='A'&&c<='Z'?(unsigned char)(c+('a'-'A')):c;}
inline bool SameName(const char* a,const char* b) {
    const unsigned na=Length(a,NameCapacity),nb=Length(b,NameCapacity);
    if(na>=NameCapacity||nb>=NameCapacity||na!=nb)return false;
    for(unsigned i=0;i<na;++i)if(Fold((unsigned char)a[i])!=Fold((unsigned char)b[i]))return false;
    return true;
}
inline bool Id(const uint8_t* id){if(!id)return false;for(int i=0;i<16;++i)if(id[i])return true;return false;}
struct Request {
    uint8_t operation[16]; // exact FVS2 save UUID for this operation
    uint32_t owner,guild,server,slot,item,serial,count;
    uint64_t expectedRevision;
    WorldAttachmentV1::Identity route;
    char previous[NameCapacity],desired[NameCapacity];
};
inline bool Valid(const Request& q){
    const unsigned old=Length(q.previous,NameCapacity);
    return Id(q.operation)&&q.owner&&q.owner<=999999&&q.guild&&q.guild<=999999&&
        q.server>=1&&q.server<=99&&q.slot<PhysicalSlots&&q.item==ScrollItem&&q.serial&&q.count>=1&&q.count<=99&&
        q.expectedRevision<0x7ffffffffffffffeULL&&WorldAttachmentV1::Valid(q.route)&&
        old>0&&old<NameCapacity&&NewName(q.desired)&&!SameName(q.previous,q.desired);
}
inline bool Same(const Request& a,const Request& b) {
    return Valid(a)&&Valid(b)&&!memcmp(a.operation,b.operation,16)&&
        a.owner==b.owner&&a.guild==b.guild&&a.server==b.server&&a.slot==b.slot&&
        a.item==b.item&&a.serial==b.serial&&a.count==b.count&&a.expectedRevision==b.expectedRevision&&
        WorldAttachmentV1::Matches(a.route,b.route,true)&&
        !strcmp(a.previous,b.previous)&&!strcmp(a.desired,b.desired);
}
struct Intent {uint32_t slot,serial,guild;char previous[NameCapacity],desired[NameCapacity];};
#pragma pack(push,1)
struct SaveTag {
    uint32_t magic;uint16_t version,bytes;
    uint32_t owner,server,guild,slot,item,serial,count;
    uint64_t revision,nonce;
    uint8_t operation[16];char previous[NameCapacity],desired[NameCapacity];
};
#pragma pack(pop)
static_assert(sizeof(SaveTag)==164,"Guild Rename fixed save trailer");
static constexpr uint32_t SaveMagic=0x314e5247u;
inline bool OldName(const char* s){
    const unsigned n=Length(s,NameCapacity);
    if(!n||n>=NameCapacity)return false;
    for(unsigned i=0;i<n;++i)if((unsigned char)s[i]<32||(unsigned char)s[i]==127)return false;
    return true;
}
inline SaveTag Tag(const Request& q,uint64_t nonce){
    SaveTag t={};t.magic=SaveMagic;t.version=1;t.bytes=sizeof(t);
    t.owner=q.owner;t.server=q.server;t.guild=q.guild;t.slot=q.slot;t.item=q.item;t.serial=q.serial;t.count=q.count;
    t.revision=q.expectedRevision;t.nonce=nonce;memcpy(t.operation,q.operation,16);
    memcpy(t.previous,q.previous,NameCapacity);memcpy(t.desired,q.desired,NameCapacity);return t;
}
inline bool Valid(const SaveTag& t){
    return t.magic==SaveMagic&&t.version==1&&t.bytes==sizeof(t)&&Id(t.operation)&&
        t.owner&&t.owner<=999999&&t.server&&t.server<=99&&t.guild&&t.guild<=999999&&
        t.slot<PhysicalSlots&&t.item==ScrollItem&&t.serial&&t.count&&t.count<=99&&
        t.revision<0x7ffffffffffffffeULL&&t.nonce&&OldName(t.previous)&&NewName(t.desired)&&
        !SameName(t.previous,t.desired);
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
inline bool ExactAfter(const Request& q,const Inventory& i) {
    if(!Valid(q)||i.slot!=q.slot)return false;
    if(q.count==1)return !i.present&&i.item==0&&i.serial==0&&i.count==0;
    return i.present&&i.usable&&!i.equipped&&i.item==q.item&&i.serial==q.serial&&i.count==q.count-1;
}
inline bool CanPrepare(const Request& q,const Inventory& i,const WorldAttachmentV1::Identity& route,
    bool sameEndpoint,bool master,bool fencedBaseline,bool ready,bool conflict) {
    return master&&fencedBaseline&&ready&&!conflict&&ExactBefore(q,i)&&
        WorldAttachmentV1::Matches(route,q.route,sameEndpoint);
}
enum Outcome { Unknown=0,Committed=1,Rejected=2 };
struct Receipt {Request request;unsigned outcome;uint64_t revision;};
inline bool ValidReceipt(const Request& q,const Receipt& a) {
    return Same(q,a.request)&&((a.outcome==Committed&&a.revision==q.expectedRevision+1)||
        (a.outcome==Rejected&&a.revision==q.expectedRevision));
}
enum State {Empty,Prepared,Submitted,CommitKnown,RejectKnown,Applied,Released,ReloadRequired};
class Reservation {
    Request q_;State state_;
public:
    Reservation():q_{},state_(Empty){}
    State Get()const{return state_;}
    bool Prepare(const Request& q,const Inventory& item,const WorldAttachmentV1::Identity& route,
                 bool endpoint,bool master,bool baseline,bool ready,bool conflict){
        if(state_!=Empty||!CanPrepare(q,item,route,endpoint,master,baseline,ready,conflict))return false;
        q_=q;state_=Prepared;return true;
    }
    bool Submit(){if(state_!=Prepared)return false;state_=Submitted;return true;}
    bool CancelUnsent(){if(state_!=Prepared)return false;state_=Released;return true;}
    bool BlocksOwnerSave()const{
        return state_==Prepared||state_==Submitted||state_==CommitKnown||state_==RejectKnown||state_==ReloadRequired;
    }
    // Caller MUST authenticate a durable database receipt. A timeout,
    // transport error or merely accepted/journaled request is not terminal.
    bool Accept(const Receipt& receipt,bool durableProof){
        if(!durableProof||state_!=Submitted||!ValidReceipt(q_,receipt))return false;
        state_=receipt.outcome==Committed?CommitKnown:RejectKnown;return true;
    }
    bool CanApply(const Inventory& resident,const WorldAttachmentV1::Identity& route,bool sameEndpoint){
        if(state_!=CommitKnown)return false;
        if(!WorldAttachmentV1::Matches(route,q_.route,sameEndpoint)||!ExactBefore(q_,resident)){
            state_=ReloadRequired;return false;
        }
        return true;
    }
    // The integration holds the owner lock throughout CanApply, exact
    // decrement and CompleteApplied. Never release merely on authorization.
    bool CompleteApplied(const Inventory& after,const WorldAttachmentV1::Identity& route,bool sameEndpoint){
        if(state_!=CommitKnown)return false;
        if(!WorldAttachmentV1::Matches(route,q_.route,sameEndpoint)||!ExactAfter(q_,after)){
            state_=ReloadRequired;return false;
        }
        state_=Applied;return true;
    }
    bool CompleteRejected(const Inventory& resident,const WorldAttachmentV1::Identity& route,bool sameEndpoint){
        if(state_!=RejectKnown)return false;
        if(!WorldAttachmentV1::Matches(route,q_.route,sameEndpoint)||!ExactBefore(q_,resident)){
            state_=ReloadRequired;return false;
        }
        state_=Released;return true;
    }
    // A newly admitted session must load the authoritative DB snapshot,
    // never apply a historical decrement to a reused live inventory slot.
    bool RecoverByReload(bool authoritativeSnapshot,bool previousOwnerRetired){
        if(state_!=ReloadRequired||!authoritativeSnapshot||!previousOwnerRetired)return false;
        state_=Released;return true;
    }
};
}
