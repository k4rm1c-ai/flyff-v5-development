#ifndef FV5_PK_CLAIM_TERMINAL_V1_H
#define FV5_PK_CLAIM_TERMINAL_V1_H
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <map>

namespace PkClaimTerminalV1 {
struct Evidence {
    bool journalAbsent, queryComplete, noReceipt, noLedgerClaim, exactRevision;
    bool Proven() const {
        return journalAbsent&&queryComplete&&noReceipt&&noLedgerClaim&&exactRevision;
    }
};
struct Denial {
    uint32_t owner;
    uint64_t revision;
};
class Book {
    std::map<std::string,Denial> denied_;
    size_t limit_;
    static bool HasId(const unsigned char* id) {
        if(!id)return false;
        for(size_t i=0;i<16;++i)if(id[i])return true;
        return false;
    }
public:
    explicit Book(size_t limit=65536):limit_(limit){}
    bool Denied(const unsigned char* id)const {
        return HasId(id)&&denied_.count(std::string((const char*)id,16))!=0;
    }
    // Only prune older UUIDs for an owner after SQL proves a newer revision.
    // The native pre-admission query also requires exact current revision,
    // so a delayed packet at an older revision cannot be published.
    bool Remember(const unsigned char* id,uint32_t owner,uint64_t revision,const Evidence& proof) {
        if(!HasId(id)||!owner||!proof.Proven())return false;
        if(Denied(id))return true;
        for(auto it=denied_.begin();it!=denied_.end();)
            if(it->second.owner==owner&&it->second.revision<revision)it=denied_.erase(it);
            else ++it;
        if(denied_.size()>=limit_)return false;
        denied_.emplace(std::string((const char*)id,16),Denial{owner,revision});
        return true;
    }
    size_t Size()const{return denied_.size();}
};
}
#endif
