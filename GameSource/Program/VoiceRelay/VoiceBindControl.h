#pragma once
#include "VoiceBindToken.h"
#include <cstring>

// Versioned World-to-relay control message. Send only over the authenticated
// service channel; the HMAC is defense in depth, not transport encryption.
namespace VoiceBindControl {
#pragma pack(push,1)
struct Event {
    uint32_t version,kind,character,owner,revision,sequence;
    uint64_t session,expiresMs;
    unsigned char token[16];
};
struct SignedEvent { Event event; unsigned char mac[32]; };
#pragma pack(pop)

inline bool Mac(const unsigned char key[32],const Event& event,unsigned char out[32]) {
    BCRYPT_ALG_HANDLE algorithm=nullptr;
    NTSTATUS status=BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,
        nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if(status<0) return false;
    status=BCryptHash(algorithm,const_cast<unsigned char*>(key),32,
        reinterpret_cast<unsigned char*>(const_cast<Event*>(&event)),sizeof(event),out,32);
    BCryptCloseAlgorithmProvider(algorithm,0);
    return status>=0;
}
inline bool ValidShape(const Event& event) {
    return event.version==2 && (event.kind==1 || event.kind==2) &&
        event.character && event.owner && event.session && event.revision &&
        event.sequence && (event.kind==2 || event.expiresMs);
}
inline bool Seal(const unsigned char key[32],const Event& event,SignedEvent& signedEvent) {
    if(!ValidShape(event)) return false;
    signedEvent.event=event;
    return Mac(key,event,signedEvent.mac);
}
inline bool Verify(const unsigned char key[32],const SignedEvent& signedEvent,uint32_t lastSequence) {
    if(!ValidShape(signedEvent.event) || signedEvent.event.sequence<=lastSequence) return false;
    unsigned char expected[32];
    if(!Mac(key,signedEvent.event,expected)) return false;
    unsigned difference=0;
    for(size_t i=0;i<32;i++) difference|=expected[i]^signedEvent.mac[i];
    return difference==0;
}
inline bool ApplyTrusted(const SignedEvent& signedEvent,const VoiceSessionKey& current,
                         uint64_t nowMs,VoiceBindRegistry& registry) {
    const Event& event=signedEvent.event;
    if(event.character!=current.character || event.owner!=current.owner ||
       event.session!=current.session || event.revision!=current.revision) return false;
    if(event.kind==2) { registry.RevokeIfMatches(current); return true; }
    VoiceBindToken token{};
    std::memcpy(token.bytes.data(),event.token,sizeof(event.token));
    token.expiresMs=event.expiresMs;
    return registry.ImportTrusted(current,token,nowMs);
}
inline bool Apply(const unsigned char key[32],const SignedEvent& signedEvent,
                  const VoiceSessionKey& current,uint64_t nowMs,
                  uint32_t& lastSequence,VoiceBindRegistry& registry) {
    if(!Verify(key,signedEvent,lastSequence) ||
       signedEvent.event.sequence!=lastSequence+1 ||
       !ApplyTrusted(signedEvent,current,nowMs,registry)) return false;
    lastSequence=signedEvent.event.sequence;
    return true;
}
}
