#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <cstdint>
#include <map>
#include <mutex>

// World derives this key from its authenticated live CUser; no client field
// may populate it. The relay receives the same key over signed control.
struct VoiceSessionKey {
    uint32_t character;
    uint32_t owner;
    uint64_t session;
    uint32_t revision;
};

struct VoiceBindToken {
    std::array<unsigned char,16> bytes;
    uint64_t expiresMs;
};

class VoiceBindRegistry {
    struct Pending { VoiceSessionKey key; VoiceBindToken token; };
    std::map<uint32_t,Pending> pending_;
    mutable std::mutex mutex_;
    static bool SameKey(const VoiceSessionKey& a,const VoiceSessionKey& b) {
        return a.character==b.character && a.owner==b.owner &&
            a.session==b.session && a.revision==b.revision;
    }
    static bool SameToken(const std::array<unsigned char,16>& a,
                          const std::array<unsigned char,16>& b) {
        unsigned char difference=0;
        for(size_t i=0;i<a.size();++i) difference |= a[i]^b[i];
        return difference==0;
    }
public:
    // Relay imports only after its signed World-control channel validates the
    // issuing owner/session. The caller is responsible for that signature.
    bool ImportTrusted(const VoiceSessionKey& key,const VoiceBindToken& token,uint64_t nowMs) {
        std::lock_guard<std::mutex> guard(mutex_);
        if(!key.character || !key.owner || !key.session || !key.revision ||
           token.expiresMs<=nowMs || token.expiresMs-nowMs>30000 ||
           (pending_.size()>=1024 && pending_.find(key.character)==pending_.end())) return false;
        pending_[key.character]=Pending{key,token};
        return true;
    }
    bool Issue(const VoiceSessionKey& key,uint64_t nowMs,VoiceBindToken& out) {
        std::lock_guard<std::mutex> guard(mutex_);
        if(!key.character || !key.owner || !key.session || !key.revision ||
           (pending_.size()>=1024 && pending_.find(key.character)==pending_.end())) return false;
        VoiceBindToken token{};
        if(BCryptGenRandom(nullptr,token.bytes.data(),
            static_cast<ULONG>(token.bytes.size()),BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0) return false;
        token.expiresMs=nowMs+30000;
        if(token.expiresMs<nowMs) return false;
        pending_[key.character]=Pending{key,token};
        out=token;
        return true;
    }
    bool Consume(uint32_t character,const std::array<unsigned char,16>& claim,
                 const VoiceSessionKey& current,uint64_t nowMs) {
        std::lock_guard<std::mutex> guard(mutex_);
        auto it=pending_.find(character);
        if(it==pending_.end()) return false;
        const Pending pending=it->second;
        pending_.erase(it); // One attempt, including a forged or expired claim.
        return character==current.character && SameKey(pending.key,current) &&
            nowMs<=pending.token.expiresMs && SameToken(claim,pending.token.bytes);
    }
    void Revoke(uint32_t character) { std::lock_guard<std::mutex> guard(mutex_); pending_.erase(character); }
    void RevokeIfMatches(const VoiceSessionKey& key) {
        std::lock_guard<std::mutex> guard(mutex_);
        auto it=pending_.find(key.character);
        if(it!=pending_.end() && SameKey(it->second.key,key)) pending_.erase(it);
    }
    void Clear() { std::lock_guard<std::mutex> guard(mutex_); pending_.clear(); }
    size_t PendingCount() const { std::lock_guard<std::mutex> guard(mutex_); return pending_.size(); }
};
