#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/pk.h>
#include <psa/crypto.h>
#include "VoiceControlPipeServer.h"
#include "VoiceServiceKey.h"
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace {
std::atomic<bool> running{true};
BOOL WINAPI OnConsole(DWORD event) {
    if(event==CTRL_C_EVENT || event==CTRL_BREAK_EVENT || event==CTRL_CLOSE_EVENT) {
        running=false;return TRUE;
    }
    return FALSE;
}
uint32_t Read32(const unsigned char* p) {
    return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];
}
void Write32(unsigned char* p,uint32_t value) {
    p[0]=static_cast<unsigned char>(value>>24);
    p[1]=static_cast<unsigned char>(value>>16);
    p[2]=static_cast<unsigned char>(value>>8);
    p[3]=static_cast<unsigned char>(value);
}
bool WriteExact(mbedtls_ssl_context& ssl,const unsigned char* bytes,size_t size) {
    const uint64_t deadline=GetTickCount64()+1000;
    for(size_t at=0;at<size;) {
        if(GetTickCount64()>deadline) return false;
        int n=mbedtls_ssl_write(&ssl,bytes+at,size-at);
        if(n==MBEDTLS_ERR_SSL_WANT_READ || n==MBEDTLS_ERR_SSL_WANT_WRITE) {
            Sleep(1);continue;
        }
        if(n<=0) return false;
        at+=n;
    }
    return true;
}
bool ReadExact(mbedtls_ssl_context& ssl,unsigned char* bytes,size_t size) {
    const uint64_t deadline=GetTickCount64()+5000;
    for(size_t at=0;at<size;) {
        if(GetTickCount64()>deadline) return false;
        int n=mbedtls_ssl_read(&ssl,bytes+at,size-at);
        if(n==MBEDTLS_ERR_SSL_WANT_READ || n==MBEDTLS_ERR_SSL_WANT_WRITE ||
           n==MBEDTLS_ERR_SSL_TIMEOUT) continue;
        if(n<=0) return false;
        at+=n;
    }
    return true;
}
struct Peer {
    mbedtls_net_context net;
    mbedtls_ssl_context ssl;
    VoiceSessionKey session{};
    std::array<unsigned char,520> input{};
    size_t inputSize=0;
    uint32_t lastSequence=0;
    std::map<uint32_t,uint32_t> outboundSequence;
    uint64_t lastRefill=0;
    unsigned budget=5;
    Peer() { mbedtls_net_init(&net);mbedtls_ssl_init(&ssl); }
    ~Peer() { mbedtls_ssl_free(&ssl);mbedtls_net_free(&net); }
};
bool Handshake(Peer& peer,mbedtls_ssl_config& config) {
    if(mbedtls_ssl_setup(&peer.ssl,&config)!=0) return false;
    mbedtls_ssl_set_bio(&peer.ssl,&peer.net,mbedtls_net_send,
                        mbedtls_net_recv,mbedtls_net_recv_timeout);
    const uint64_t deadline=GetTickCount64()+5000;
    int result=0;
    do { result=mbedtls_ssl_handshake(&peer.ssl); }
    while((result==MBEDTLS_ERR_SSL_WANT_READ || result==MBEDTLS_ERR_SSL_WANT_WRITE ||
           result==MBEDTLS_ERR_SSL_TIMEOUT) &&
          GetTickCount64()<deadline);
    return result==0;
}
bool Bind(Peer& peer,VoiceRelaySession& relay,std::mutex& relayMutex) {
    unsigned char request[21]{};
    if(!ReadExact(peer.ssl,request,sizeof(request)) || request[0]!=1) return false;
    const uint32_t character=Read32(request+1);
    std::array<unsigned char,16> token{};
    std::memcpy(token.data(),request+5,token.size());
    bool authorized=false;
    {
        std::lock_guard<std::mutex> guard(relayMutex);
        authorized=relay.ConsumeBind(character,token,GetTickCount64()) &&
            relay.GetSession(character,peer.session);
    }
    SecureZeroMemory(token.data(),token.size());
    if(!authorized) return false;
    unsigned char accepted=1;
    return WriteExact(peer.ssl,&accepted,1);
}
// Returns 1 frame, 0 no complete frame, -1 disconnected/invalid.
int Poll(Peer& peer,bool& party,std::vector<unsigned char>& opus) {
    if(peer.inputSize<peer.input.size()) {
        int n=mbedtls_ssl_read(&peer.ssl,peer.input.data()+peer.inputSize,
                               peer.input.size()-peer.inputSize);
        if(n>0) peer.inputSize+=n;
        else if(n!=MBEDTLS_ERR_SSL_TIMEOUT && n!=MBEDTLS_ERR_SSL_WANT_READ &&
                n!=MBEDTLS_ERR_SSL_WANT_WRITE) return -1;
    }
    if(peer.inputSize<8) return 0;
    const auto* p=peer.input.data();
    const uint16_t size=static_cast<uint16_t>((p[6]<<8)|p[7]);
    if(p[0]!=2 || p[1]>1 || size<1 || size>512) return -1;
    if(peer.inputSize<static_cast<size_t>(8+size)) return 0;
    const uint32_t sequence=Read32(p+2);
    if(!sequence || sequence<=peer.lastSequence) return -1;
    const uint64_t now=GetTickCount64();
    if(now>peer.lastRefill) {
        const uint64_t refill=(now-peer.lastRefill)/20;
        if(refill) {
            peer.budget=static_cast<unsigned>(
                peer.budget+refill>=5?5:peer.budget+refill);
            peer.lastRefill+=refill*20;
        }
    }
    if(!peer.budget) return -1;
    --peer.budget;peer.lastSequence=sequence;party=p[1]!=0;
    opus.assign(p+8,p+8+size);
    const size_t remaining=peer.inputSize-(8+size);
    for(size_t i=0;i<remaining;i++) peer.input[i]=peer.input[8+size+i];
    peer.inputSize=remaining;
    return 1;
}
bool Send(Peer& peer,const RelayState142::Frame& frame,uint32_t sequence) {
    if(frame.opus.empty() || frame.opus.size()>512) return false;
    unsigned char header[11]={3};
    Write32(header+1,frame.source);Write32(header+5,sequence);
    header[9]=static_cast<unsigned char>(frame.opus.size()>>8);
    header[10]=static_cast<unsigned char>(frame.opus.size());
    return WriteExact(peer.ssl,header,sizeof(header)) &&
           WriteExact(peer.ssl,frame.opus.data(),frame.opus.size());
}
} // namespace

// Arguments: bind address, TCP port, local control pipe, server cert, server
// private key, CurrentUser-DPAPI protected World/relay control key blob.
int main(int argc,char** argv) {
    if(argc!=7 || psa_crypto_init()!=PSA_SUCCESS) return 2;
    VoiceServiceKey::Key key{};
    wchar_t keyPath[MAX_PATH]{};
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,argv[6],-1,
                            keyPath,MAX_PATH) ||
       !VoiceServiceKey::LoadFile(keyPath,key)) return 3;
    VoiceRelaySession relay(key);
    std::mutex relayMutex;
    VoiceControlPipeServer control(relay,relayMutex,key,argv[3]);
    SecureZeroMemory(key.data(),key.size());
    if(!control.Start()) return 4;
    mbedtls_x509_crt certificate;mbedtls_x509_crt_init(&certificate);
    mbedtls_pk_context privateKey;mbedtls_pk_init(&privateKey);
    mbedtls_ssl_config config;mbedtls_ssl_config_init(&config);
    mbedtls_net_context listener;mbedtls_net_init(&listener);
    int status=5;
    if(mbedtls_x509_crt_parse_file(&certificate,argv[4])!=0 ||
       mbedtls_pk_parse_keyfile(&privateKey,argv[5],"")!=0 ||
       mbedtls_ssl_config_defaults(&config,MBEDTLS_SSL_IS_SERVER,
           MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT)!=0 ||
       mbedtls_ssl_conf_own_cert(&config,&certificate,&privateKey)!=0)
        goto cleanup;
    mbedtls_ssl_conf_read_timeout(&config,20);
    if(mbedtls_net_bind(&listener,argv[1],argv[2],MBEDTLS_NET_PROTO_TCP)!=0)
        goto cleanup;
    SetConsoleCtrlHandler(OnConsole,TRUE);
    {
        std::map<uint32_t,std::unique_ptr<Peer>> peers;
        while(running) {
            if(mbedtls_net_poll(&listener,MBEDTLS_NET_POLL_READ,10)==MBEDTLS_NET_POLL_READ &&
               peers.size()<64) {
                std::unique_ptr<Peer> peer(new Peer());
                if(mbedtls_net_accept(&listener,&peer->net,nullptr,0,nullptr)==0 &&
                   Handshake(*peer,config) && Bind(*peer,relay,relayMutex) &&
                   !peers.count(peer->session.character)) {
                    peer->lastRefill=GetTickCount64();
                    peers.emplace(peer->session.character,std::move(peer));
                }
            }
            for(auto it=peers.begin();it!=peers.end();) {
                Peer& peer=*it->second;
                bool valid=false;
                {
                    std::lock_guard<std::mutex> guard(relayMutex);
                    valid=relay.SessionMatches(peer.session);
                }
                if(!valid) { it=peers.erase(it);continue; }
                bool party=false;std::vector<unsigned char> opus;
                int received=0;
                if(peer.inputSize || mbedtls_ssl_get_bytes_avail(&peer.ssl)>0 ||
                   mbedtls_net_poll(&peer.net,MBEDTLS_NET_POLL_READ,0)==MBEDTLS_NET_POLL_READ)
                    received=Poll(peer,party,opus);
                if(received<0) { it=peers.erase(it);continue; }
                if(received>0) {
                    std::lock_guard<std::mutex> guard(relayMutex);
                    for(const auto& target:peers) if(target.first!=peer.session.character &&
                        relay.SessionMatches(target.second->session))
                        relay.Queue(peer.session.character,target.first,party,
                                    GetTickCount64(),opus);
                }
                ++it;
            }
            RelayState142::Frame frame;
            for(int count=0;count<16;count++) {
                bool due=false;
                {
                    std::lock_guard<std::mutex> guard(relayMutex);
                    due=relay.Deliver(GetTickCount64(),frame);
                }
                if(!due) break;
                auto target=peers.find(frame.target);
                if(target!=peers.end()) {
                    Peer& recipient=*target->second;
                    uint32_t& sequence=recipient.outboundSequence[frame.source];
                    if(sequence==UINT32_MAX ||
                       !Send(recipient,frame,++sequence)) peers.erase(target);
                }
            }
            Sleep(2);
        }
        peers.clear();
    }
    status=0;
cleanup:
    control.Stop();
    mbedtls_net_free(&listener);mbedtls_ssl_config_free(&config);
    mbedtls_pk_free(&privateKey);mbedtls_x509_crt_free(&certificate);
    return status;
}
