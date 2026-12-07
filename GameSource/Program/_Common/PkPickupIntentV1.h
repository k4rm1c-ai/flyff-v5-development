#ifndef FV5_PK_PICKUP_INTENT_V1_H
#define FV5_PK_PICKUP_INTENT_V1_H
#include <stdint.h>
#include <string.h>
namespace PkPickupIntentV1 {
enum Phase { Idle=0, NeedBaseline=1, Saving=2, Ready=3, Claiming=4 };
static const uint32_t LifetimeMs=15000;
static const unsigned MaxBaselines=2;
inline bool HasId(const unsigned char* id) {
    if(!id)return false;
    for(int i=0;i<16;++i)if(id[i])return true;
    return false;
}
// This is only a local user request. No durable ground reservation exists
// until the normal PK claim producer admits its immutable packet.
struct Intent {
    Phase phase;
    uint32_t object,world,start,pet;
    uint64_t session,revision;
    unsigned attempts;
    bool flying;
    unsigned char eventId[16],claimId[16];
    Intent():phase(Idle),object(0),world(0),start(0),pet(0),session(0),
        revision(0),attempts(0),flying(false) {
        memset(eventId,0,16);memset(claimId,0,16);
    }
    void Clear(){*this=Intent();}
    bool Active()const{return phase!=Idle;}
    bool Expired(uint32_t now)const{return Active()&&uint32_t(now-start)>=LifetimeMs;}
    bool Matches(uint32_t obj,uint32_t w,uint64_t nonce,const unsigned char* event)const {
        return Active()&&object==obj&&world==w&&session==nonce&&HasId(event)&&!memcmp(eventId,event,16);
    }
    bool Queue(uint32_t obj,uint32_t w,uint64_t nonce,const unsigned char* event,bool fly,uint32_t now,uint32_t actor=0) {
        if(!obj||obj==UINT32_MAX||!w||w==UINT32_MAX||!nonce||!HasId(event)||actor==UINT32_MAX||(actor&&fly))return false;
        if(Expired(now))Clear();
        if(Active())return Matches(obj,w,nonce,event)&&flying==fly&&pet==actor;
        phase=NeedBaseline;object=obj;world=w;session=nonce;flying=fly;start=now;pet=actor;
        memcpy(eventId,event,16);return true;
    }
    bool Arm(uint64_t nonce,uint64_t rev,uint32_t now) {
        if(phase!=NeedBaseline||nonce!=session||Expired(now)||attempts>=MaxBaselines||rev>=INT64_MAX)return false;
        ++attempts;revision=rev;phase=Saving;return true;
    }
    bool Finish(uint64_t nonce,uint64_t rev,bool success,uint32_t now) {
        if(phase!=Saving||nonce!=session||revision!=rev)return false;
        if(!success||Expired(now)){Clear();return false;}
        revision=rev+1;phase=Ready;return true;
    }
    bool Refresh(uint32_t now) {
        if(Expired(now)||attempts>=MaxBaselines){Clear();return false;}
        phase=NeedBaseline;revision=0;memset(claimId,0,16);return true;
    }
    bool StartClaim(uint64_t rev,const unsigned char* id,uint32_t now) {
        if(phase!=Ready||revision!=rev||Expired(now)||!HasId(id))return false;
        memcpy(claimId,id,16);phase=Claiming;return true;
    }
    bool ClaimMatches(const unsigned char* event,const unsigned char* claim)const {
        return phase==Claiming&&HasId(event)&&HasId(claim)&&!memcmp(eventId,event,16)&&!memcmp(claimId,claim,16);
    }
    // Only the authenticated terminal never-admitted result may do this.
    bool RetryRejected(const unsigned char* event,const unsigned char* claim,uint64_t rev,uint32_t now) {
        return ClaimMatches(event,claim)&&revision==rev&&Refresh(now);
    }
};
}
#endif
