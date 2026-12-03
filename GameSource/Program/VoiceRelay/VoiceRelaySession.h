#pragma once
#include "RelayState142.h"
#include "VoiceBindControl.h"
#include <array>

// Relay-side gate. A client bind is accepted only after signed World state
// and signed token control agree on the same live session.
class VoiceRelaySession {
    RelayState142 route_;
    VoiceBindRegistry binds_;
    std::array<unsigned char,32> baseKey_;
    std::array<unsigned char,32> controlKey_;
    uint32_t bindSequence_=0;
public:
    explicit VoiceRelaySession(const std::array<unsigned char,32>& key)
        :route_(key),baseKey_(key),controlKey_{} {}
    // The relay sends this nonce to World over its authenticated control
    // connection. Both sides derive a per-connection HMAC key; no old signed
    // state or bind event remains valid after reconnect.
    static bool DeriveEpochKey(const std::array<unsigned char,32>& base,
                               const std::array<unsigned char,16>& nonce,
                               std::array<unsigned char,32>& derived) {
        BCRYPT_ALG_HANDLE algorithm=nullptr;
        NTSTATUS status=BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,
            nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG);
        if(status<0) return false;
        const unsigned char label[]={'F','V','5','-','V','O','I','C','E','-','E','P','O','C','H',2};
        unsigned char input[sizeof(label)+16];
        std::memcpy(input,label,sizeof(label));
        std::memcpy(input+sizeof(label),nonce.data(),nonce.size());
        status=BCryptHash(algorithm,const_cast<unsigned char*>(base.data()),
            static_cast<ULONG>(base.size()),input,sizeof(input),
            derived.data(),static_cast<ULONG>(derived.size()));
        BCryptCloseAlgorithmProvider(algorithm,0);
        return status>=0;
    }
    bool Connect(std::array<unsigned char,16>& nonce) {
        Disconnect();
        if(BCryptGenRandom(nullptr,nonce.data(),static_cast<ULONG>(nonce.size()),
            BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0 ||
           !DeriveEpochKey(baseKey_,nonce,controlKey_)) return false;
        route_=RelayState142(controlKey_);
        route_.Connect();
        return true;
    }
    void Disconnect() { route_.Disconnect();binds_.Clear();bindSequence_=0; }
    bool ApplyWorld(const VoiceControlWire140::SignedEvent& event) {
        if(!route_.Apply(event)) return false;
        if(event.event.kind==2) binds_.Revoke(event.event.character);
        return true;
    }
    bool ApplyBind(const VoiceBindControl::SignedEvent& event,uint64_t nowMs) {
        const auto& e=event.event;
        VoiceSessionKey session{e.character,e.owner,e.session,e.revision};
        if(!route_.SessionMatches(e.character,e.owner,e.session,e.revision) &&
           e.kind!=2) return false;
        return VoiceBindControl::Apply(controlKey_.data(),event,session,
                                       nowMs,bindSequence_,binds_);
    }
    bool ConsumeBind(uint32_t character,const std::array<unsigned char,16>& token,
                     const VoiceSessionKey& session,uint64_t nowMs) {
        return route_.SessionMatches(character,session.owner,session.session,
                                     session.revision) &&
            binds_.Consume(character,token,session,nowMs);
    }
    bool ConsumeBind(uint32_t character,const std::array<unsigned char,16>& token,
                     uint64_t nowMs) {
        RelayState142::Player player{};
        if(!route_.Lookup(character,player)) return false;
        const VoiceSessionKey current{character,player.owner,player.session,player.revision};
        return binds_.Consume(character,token,current,nowMs);
    }
    bool GetSession(uint32_t character,VoiceSessionKey& out) const {
        RelayState142::Player player{};
        if(!route_.Lookup(character,player)) return false;
        out=VoiceSessionKey{character,player.owner,player.session,player.revision};
        return true;
    }
    bool SessionMatches(const VoiceSessionKey& key) const {
        return route_.SessionMatches(key.character,key.owner,key.session,key.revision);
    }
    bool Route(uint32_t source,uint32_t target,bool party) const {
        return route_.Route(source,target,party);
    }
    bool Queue(uint32_t source,uint32_t target,bool party,uint64_t nowMs,
               const std::vector<unsigned char>& packet) {
        return route_.Queue(source,target,party,nowMs,packet);
    }
    bool Deliver(uint64_t nowMs,RelayState142::Frame& frame) {
        return route_.Deliver(nowMs,frame);
    }
    size_t PendingBinds() const { return binds_.PendingCount(); }
};
