#pragma once
#include "VoiceRelaySession.h"
#include <cstring>

// One duplex control stream per relay epoch. World sends no token until the
// relay proves knowledge of the provisioned service key for its fresh nonce.
class VoiceWorldControlTransport {
public:
#pragma pack(push,1)
    struct Challenge { unsigned char nonce[16]; unsigned char proof[32]; };
#pragma pack(pop)
private:
    HANDLE pipe_=INVALID_HANDLE_VALUE;
    std::array<unsigned char,32> epochKey_{};
    uint32_t stateSequence_=0,bindSequence_=0;
    static bool Exact(HANDLE pipe,void* data,DWORD size,bool write) {
        unsigned char* p=static_cast<unsigned char*>(data);
        for(DWORD at=0;at<size;) {
            DWORD count=0;
            BOOL okay=write?WriteFile(pipe,p+at,size-at,&count,nullptr):
                ReadFile(pipe,p+at,size-at,&count,nullptr);
            if(!okay || !count) return false;
            at+=count;
        }
        return true;
    }
    static bool Same(const unsigned char* a,const unsigned char* b,size_t count) {
        unsigned difference=0;
        for(size_t i=0;i<count;i++) difference|=a[i]^b[i];
        return difference==0;
    }
public:
    ~VoiceWorldControlTransport() { Disconnect(); }
    bool IsConnected() const { return pipe_!=INVALID_HANDLE_VALUE; }
    void Disconnect() {
        if(pipe_!=INVALID_HANDLE_VALUE) CloseHandle(pipe_);
        pipe_=INVALID_HANDLE_VALUE;
        SecureZeroMemory(epochKey_.data(),epochKey_.size());
        stateSequence_=bindSequence_=0;
    }
    static bool MakeChallenge(const std::array<unsigned char,32>& base,
                              const std::array<unsigned char,16>& nonce,Challenge& out) {
        std::memcpy(out.nonce,nonce.data(),nonce.size());
        std::array<unsigned char,32> epoch{};
        if(!VoiceRelaySession::DeriveEpochKey(base,nonce,epoch)) return false;
        const unsigned char label[]={'R','E','L','A','Y','-','P','R','O','O','F',2};
        BCRYPT_ALG_HANDLE algorithm=nullptr;
        NTSTATUS status=BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,
            nullptr,BCRYPT_ALG_HANDLE_HMAC_FLAG);
        if(status<0) return false;
        status=BCryptHash(algorithm,epoch.data(),static_cast<ULONG>(epoch.size()),
            const_cast<unsigned char*>(label),sizeof(label),out.proof,sizeof(out.proof));
        BCryptCloseAlgorithmProvider(algorithm,0);
        SecureZeroMemory(epoch.data(),epoch.size());
        return status>=0;
    }
    // Takes ownership of a connected duplex pipe on success. The caller must
    // provision the base key and restrict the named pipe's local ACL.
    bool Connect(HANDLE pipe,const std::array<unsigned char,32>& base) {
        Disconnect();
        if(pipe==INVALID_HANDLE_VALUE || pipe==nullptr) return false;
        Challenge challenge{};
        if(!Exact(pipe,&challenge,sizeof(challenge),false)) return false;
        std::array<unsigned char,16> nonce{};
        std::memcpy(nonce.data(),challenge.nonce,nonce.size());
        Challenge expected{};
        if(!MakeChallenge(base,nonce,expected) ||
           !Same(challenge.proof,expected.proof,sizeof(challenge.proof)) ||
           !VoiceRelaySession::DeriveEpochKey(base,nonce,epochKey_)) {
            SecureZeroMemory(epochKey_.data(),epochKey_.size());
            return false;
        }
        pipe_=pipe;
        return true;
    }
    bool SendWorld(VoiceControlWire140::Event event) {
        if(pipe_==INVALID_HANDLE_VALUE || stateSequence_==UINT32_MAX) return false;
        event.sequence=stateSequence_+1;
        VoiceControlWire140::SignedEvent signedEvent{};
        unsigned char kind=1;
        if(!VoiceControlWire140::Seal(epochKey_.data(),event,signedEvent) ||
           !Exact(pipe_,&kind,1,true) ||
           !Exact(pipe_,&signedEvent,sizeof(signedEvent),true)) { Disconnect();return false; }
        ++stateSequence_;
        return true;
    }
    bool SendBind(VoiceBindControl::Event event) {
        if(pipe_==INVALID_HANDLE_VALUE || bindSequence_==UINT32_MAX) return false;
        event.sequence=bindSequence_+1;
        VoiceBindControl::SignedEvent signedEvent{};
        unsigned char kind=2;
        if(!VoiceBindControl::Seal(epochKey_.data(),event,signedEvent) ||
           !Exact(pipe_,&kind,1,true) ||
           !Exact(pipe_,&signedEvent,sizeof(signedEvent),true)) { Disconnect();return false; }
        ++bindSequence_;
        return true;
    }
};
