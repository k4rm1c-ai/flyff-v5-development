#ifndef V5_PK_GROUND_REGISTRY_178_H
#define V5_PK_GROUND_REGISTRY_178_H

#include <map>
#include <stdint.h>
#include <string>
#include <vector>
#include <string.h>

// World-local mirror of committed SQL events. SQL remains authoritative.
// All methods require the caller to hold the World ground-item lock.
namespace PkGroundRegistry178 {
enum Phase { PUBLISHING=1, ACTIVE=2, CLAIMING=3, CLAIMED=4 };
struct Entry {
    unsigned long objectId;
    unsigned long ownerId;
    unsigned long claimantId;
    unsigned char claimId[16];
    std::vector<unsigned char> claimPacket;
    std::vector<unsigned char> itemPayload;
    unsigned long claimSlot,claimIndex;
    unsigned long retryTick;
    Phase phase;
    bool ownerOnly,viaPet;
    unsigned long long claimSession;
    int64_t expiresUnixMs;
    Entry() : objectId(0), ownerId(0), claimantId(0), claimSlot(0),
        claimIndex(0), retryTick(0), phase(PUBLISHING),ownerOnly(true),viaPet(false),claimSession(0),expiresUnixMs(0) {
        memset(claimId,0,sizeof(claimId));
    }
};
inline bool HasId(const unsigned char id[16]) {
    if(!id)return false;
    for(int i=0;i<16;++i)if(id[i])return true;
    return false;
}
class Book {
    std::map<std::string,Entry> entries;
public:
    bool ReservePublication(const unsigned char eventId[16],unsigned long ownerId,bool ownerOnly=true,int64_t expiry=0) {
        if(!HasId(eventId)||!ownerId)return false;
        const std::string key((const char*)eventId,16);
        if(entries.find(key)!=entries.end())return false;
        Entry e;e.ownerId=ownerId;e.ownerOnly=ownerOnly;e.expiresUnixMs=expiry;
        return entries.insert(std::make_pair(key,e)).second;
    }
    // Expiry removes only World-local unclaimed mirrors. Never release
    // a claimant whose durable SQL result is still unknown.
    size_t PruneExpired(int64_t nowUnixMs) {
        if(nowUnixMs<=0)return 0;
        size_t n=0;
        for(auto it=entries.begin();it!=entries.end();)
        {
            const Entry& e=it->second;
            if((e.phase==PUBLISHING||e.phase==ACTIVE)&&e.expiresUnixMs>0&&e.expiresUnixMs<=nowUnixMs)
            {it=entries.erase(it);++n;}
            else ++it;
        }
        return n;
    }
    bool CancelUnpublished(const unsigned char eventId[16]) {
        if(!HasId(eventId))return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=PUBLISHING)return false;
        entries.erase(it);return true;
    }
    bool Published(const unsigned char eventId[16],unsigned long objectId) {
        if(!HasId(eventId)||!objectId)return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=PUBLISHING)return false;
        it->second.objectId=objectId;it->second.phase=ACTIVE;return true;
    }
    // WorldServer queues AddObj; its global object ID is assigned on a later
    // world tick. Keep the publication reservation until that ID is visible.
    // Repeated polling with the same ID is harmless, while a different ID is
    // refused so a stale object cannot replace the committed event's object.
    bool BindPublishedObject(const unsigned char eventId[16],unsigned long objectId) {
        if(!HasId(eventId)||!objectId)return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end())return false;
        if(it->second.phase==ACTIVE)return it->second.objectId==objectId;
        if(it->second.phase!=PUBLISHING)return false;
        it->second.objectId=objectId;it->second.phase=ACTIVE;return true;
    }
    bool BeginClaim(const unsigned char eventId[16],unsigned long objectId,
                    unsigned long claimantId,const unsigned char claimId[16],unsigned long long session=0) {
        if(!HasId(eventId)||!HasId(claimId)||!objectId||!claimantId)return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=ACTIVE||it->second.objectId!=objectId||
           (it->second.ownerOnly && it->second.ownerId!=claimantId))return false;
        it->second.claimantId=claimantId;it->second.claimSession=session;memcpy(it->second.claimId,claimId,16);
        it->second.phase=CLAIMING;return true;
    }
    bool SetClaimPacket(const unsigned char eventId[16],const unsigned char claimId[16],
                        const unsigned char* packet,size_t length,unsigned long retryAt) {
        if(!HasId(eventId)||!HasId(claimId)||!packet||!length||length>540672)return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=CLAIMING||
           memcmp(it->second.claimId,claimId,16))return false;
        it->second.claimPacket.assign(packet,packet+length);
        it->second.retryTick=retryAt;return true;
    }
    bool SetClaimItem(const unsigned char eventId[16],const unsigned char claimId[16],
                      const unsigned char* payload,size_t length,
                      unsigned long slot,unsigned long index,bool viaPet=false) {
        if(!HasId(eventId)||!HasId(claimId)||!payload||!length||length>16384)return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=CLAIMING||
           memcmp(it->second.claimId,claimId,16))return false;
        it->second.itemPayload.assign(payload,payload+length);
        it->second.claimSlot=slot;it->second.claimIndex=index;it->second.viaPet=viaPet;return true;
    }
    bool DueClaimPacket(unsigned long claimant,unsigned long now,std::vector<unsigned char>& packet) {
        for(std::map<std::string,Entry>::iterator it=entries.begin();it!=entries.end();++it)
            if(it->second.phase==CLAIMING&&it->second.claimantId==claimant&&
               !it->second.claimPacket.empty()&&
               (long)(now-it->second.retryTick)>=0) {
                packet=it->second.claimPacket;it->second.retryTick=now+2000;return true;
            }
        return false;
    }
    bool HasClaimant(unsigned long claimant) const {
        for(std::map<std::string,Entry>::const_iterator it=entries.begin();it!=entries.end();++it)
            if(it->second.phase==CLAIMING&&it->second.claimantId==claimant)return true;
        return false;
    }
    bool ClaimRetired(const unsigned char eventId[16],unsigned long objectId,
                      unsigned long claimantId,const unsigned char claimId[16],
                      bool sqlCommitted,bool journalRetired) {
        if(!HasId(eventId)||!HasId(claimId)||!sqlCommitted||!journalRetired)return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=CLAIMING||it->second.objectId!=objectId||
           it->second.claimantId!=claimantId||memcmp(it->second.claimId,claimId,16))return false;
        it->second.claimPacket.clear();it->second.phase=CLAIMED;return true;
    }
    bool Find(const unsigned char eventId[16],Entry& out) const {
        if(!HasId(eventId))return false;
        std::map<std::string,Entry>::const_iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end())return false;out=it->second;return true;
    }
    // A timeout cannot release a claimant; retry the same claim ID or query SQL.
    bool RetryClaim(const unsigned char eventId[16],const unsigned char claimId[16],
                    unsigned long claimantId) const {
        Entry e;return Find(eventId,e)&&e.phase==CLAIMING&&e.claimantId==claimantId&&
                         HasId(claimId)&&!memcmp(e.claimId,claimId,16);
    }
    bool RejectClaim(const unsigned char eventId[16],const unsigned char claimId[16]) {
        if(!HasId(eventId)||!HasId(claimId))return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=CLAIMING||memcmp(it->second.claimId,claimId,16))return false;
        it->second.claimantId=0;it->second.claimSession=0;memset(it->second.claimId,0,16);
        it->second.claimPacket.clear();it->second.itemPayload.clear();
        it->second.claimSlot=it->second.claimIndex=0;it->second.viaPet=false;
        it->second.phase=ACTIVE;return true;
    }
    // Retire only after removing the exact World object and reconciling SQL.
    bool Retire(const unsigned char eventId[16],unsigned long objectId) {
        if(!HasId(eventId))return false;
        std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)eventId,16));
        if(it==entries.end()||it->second.phase!=CLAIMED||it->second.objectId!=objectId)return false;
        entries.erase(it);return true;
    }
};
}
#endif
