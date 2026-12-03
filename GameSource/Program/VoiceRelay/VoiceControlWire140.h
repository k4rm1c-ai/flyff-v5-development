#ifndef VOICE_CONTROL_WIRE140_H
#define VOICE_CONTROL_WIRE140_H
#include <windows.h>
#include <bcrypt.h>
#include <cstdint>
#include <cstring>
#pragma comment(lib,"bcrypt.lib")
namespace VoiceControlWire140 {
#pragma pack(push,1)
struct Event {
    uint32_t version, kind, character, owner, world, party, revision, sequence;
    uint64_t session;
    int32_t xCentimeters, zCentimeters;
};
struct SignedEvent { Event event; unsigned char mac[32]; };
#pragma pack(pop)
inline bool Mac(const unsigned char key[32],const Event& event,unsigned char out[32]) {
    BCRYPT_ALG_HANDLE algorithm=nullptr;
    NTSTATUS status=BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if(status<0)return false;
    status=BCryptHash(algorithm,const_cast<unsigned char*>(key),32,
        reinterpret_cast<unsigned char*>(const_cast<Event*>(&event)),sizeof(event),out,32);
    BCryptCloseAlgorithmProvider(algorithm,0);
    return status>=0;
}
inline bool Seal(const unsigned char key[32],const Event& event,SignedEvent& result) {
    if(event.version!=1 || event.kind<1 || event.kind>2 || !event.character || !event.owner ||
       !event.session || !event.revision || !event.sequence)return false;
    result.event=event;return Mac(key,event,result.mac);
}
inline bool Verify(const unsigned char key[32],const SignedEvent& value,uint32_t lastSequence) {
    if(value.event.version!=1 || value.event.kind<1 || value.event.kind>2 || !value.event.character ||
       !value.event.owner || !value.event.session || !value.event.revision ||
       value.event.sequence<=lastSequence)return false;
    unsigned char expected[32];if(!Mac(key,value.event,expected))return false;
    unsigned difference=0;for(size_t i=0;i<32;i++)difference|=expected[i]^value.mac[i];
    return difference==0;
}
}
#endif
