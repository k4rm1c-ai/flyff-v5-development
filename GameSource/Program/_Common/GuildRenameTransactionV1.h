#pragma once
#include <stdint.h>
#include <string.h>
#include "WorldAttachmentV1.h"

namespace GuildRenameTransactionV1 {
// This is a contract, not an enabled item handler. Activation requires
// the paired DB projection, fenced save, durable receipt and Core publish.
static constexpr bool ItemRouteEnabled=false;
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
    const unsigned n=Length(name,NameCapacity);
    if(n<NameMin||n>NameMax||!Alpha((unsigned char)name[0]))return false;
    for(unsigned i=1;i<n;++i)if(!Alpha((unsigned char)name[i])&&!Digit((unsigned char)name[i]))return false;
    return true;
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
    return Id(q.operation)&&q.owner&&q.owner<=9999999&&q.guild&&q.guild<=999999&&
        q.server>=1&&q.server<=99&&q.slot<PhysicalSlots&&q.item==ScrollItem&&q.serial&&q.count>=1&&q.count<=9999&&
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
struct Inventory {uint32_t slot,item,serial,count;bool present,usable,equipped;};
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
