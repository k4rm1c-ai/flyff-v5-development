#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>
#include <array>
#include <cstdint>

// Single-threaded TLS 1.3/verified-certificate client. Call only from one
// network worker; audio callbacks enqueue frames instead of touching TLS.
class VoiceTlsClient {
    mbedtls_net_context net_;
    mbedtls_ssl_context ssl_;
    mbedtls_ssl_config config_;
    mbedtls_x509_crt ca_;
    bool ready_=false;
    int lastError_=0;
    uint32_t sendSequence_=0;
    std::array<unsigned char,523> receiveBuffer_{};
    size_t receiveSize_=0;
    static bool Put(mbedtls_ssl_context& ssl,const unsigned char* data,size_t size) {
        const uint64_t deadline=GetTickCount64()+5000;
        for(size_t at=0;at<size;) {
            if(GetTickCount64()>deadline) return false;
            int n=mbedtls_ssl_write(&ssl,data+at,size-at);
            if(n==MBEDTLS_ERR_SSL_WANT_READ || n==MBEDTLS_ERR_SSL_WANT_WRITE) continue;
            if(n<=0) return false;
            at+=n;
        }
        return true;
    }
    static bool Get(mbedtls_ssl_context& ssl,unsigned char* data,size_t size) {
        const uint64_t deadline=GetTickCount64()+5000;
        for(size_t at=0;at<size;) {
            if(GetTickCount64()>deadline) return false;
            int n=mbedtls_ssl_read(&ssl,data+at,size-at);
            if(n==MBEDTLS_ERR_SSL_WANT_READ || n==MBEDTLS_ERR_SSL_WANT_WRITE ||
               n==MBEDTLS_ERR_SSL_TIMEOUT) continue;
            if(n<=0) return false;
            at+=n;
        }
        return true;
    }
    static void U32(unsigned char* out,uint32_t value) {
        out[0]=static_cast<unsigned char>(value>>24);
        out[1]=static_cast<unsigned char>(value>>16);
        out[2]=static_cast<unsigned char>(value>>8);
        out[3]=static_cast<unsigned char>(value);
    }
    static uint32_t ReadU32(const unsigned char* in) {
        return (uint32_t(in[0])<<24)|(uint32_t(in[1])<<16)|
               (uint32_t(in[2])<<8)|uint32_t(in[3]);
    }
public:
    VoiceTlsClient() {
        mbedtls_net_init(&net_);mbedtls_ssl_init(&ssl_);
        mbedtls_ssl_config_init(&config_);mbedtls_x509_crt_init(&ca_);
    }
    VoiceTlsClient(const VoiceTlsClient&)=delete;
    VoiceTlsClient& operator=(const VoiceTlsClient&)=delete;
    ~VoiceTlsClient() { Close(); }
    void Close() {
        ready_=false;sendSequence_=0;receiveSize_=0;lastError_=0;
        mbedtls_ssl_free(&ssl_);mbedtls_ssl_config_free(&config_);
        mbedtls_x509_crt_free(&ca_);mbedtls_net_free(&net_);
        mbedtls_net_init(&net_);mbedtls_ssl_init(&ssl_);
        mbedtls_ssl_config_init(&config_);mbedtls_x509_crt_init(&ca_);
    }
    bool Connect(const char* host,const char* port,const char* serverName,
                 const char* caFile,uint32_t character,
                 const std::array<unsigned char,16>& oneUseToken) {
        Close();
        if(!host || !port || !serverName || !caFile || !character) {
            lastError_=1001;return false;
        }
        if(psa_crypto_init()!=PSA_SUCCESS) { lastError_=1002;return false; }
        int result=mbedtls_x509_crt_parse_file(&ca_,caFile);
        if(result!=0) { lastError_=result;return false; }
        result=mbedtls_ssl_config_defaults(&config_,MBEDTLS_SSL_IS_CLIENT,
            MBEDTLS_SSL_TRANSPORT_STREAM,MBEDTLS_SSL_PRESET_DEFAULT);
        if(result!=0) { lastError_=result;return false; }
        mbedtls_ssl_conf_ca_chain(&config_,&ca_,nullptr);
        mbedtls_ssl_conf_authmode(&config_,MBEDTLS_SSL_VERIFY_REQUIRED);
        mbedtls_ssl_conf_read_timeout(&config_,20);
        result=mbedtls_ssl_setup(&ssl_,&config_);
        if(result!=0) { lastError_=result;return false; }
        result=mbedtls_ssl_set_hostname(&ssl_,serverName);
        if(result!=0) { lastError_=result;return false; }
        result=mbedtls_net_connect(&net_,host,port,MBEDTLS_NET_PROTO_TCP);
        if(result!=0) { lastError_=result;return false; }
        mbedtls_ssl_set_bio(&ssl_,&net_,mbedtls_net_send,mbedtls_net_recv,
                            mbedtls_net_recv_timeout);
        const uint64_t deadline=GetTickCount64()+5000;
        do { result=mbedtls_ssl_handshake(&ssl_); }
        while((result==MBEDTLS_ERR_SSL_WANT_READ || result==MBEDTLS_ERR_SSL_WANT_WRITE ||
               result==MBEDTLS_ERR_SSL_TIMEOUT) &&
              GetTickCount64()<=deadline);
        if(result!=0) { lastError_=result;return false; }
        if(mbedtls_ssl_get_verify_result(&ssl_)!=0) { lastError_=1003;return false; }
        unsigned char bind[21]={1};
        U32(bind+1,character);
        for(size_t i=0;i<oneUseToken.size();i++) bind[5+i]=oneUseToken[i];
        if(!Put(ssl_,bind,sizeof(bind))) { lastError_=1004;return false; }
        unsigned char accepted=0;
        if(!Get(ssl_,&accepted,1) || accepted!=1) { lastError_=1005;return false; }
        ready_=true;
        return true;
    }
    bool SendOpus(bool party,const unsigned char* packet,uint16_t size) {
        if(!ready_ || !packet || size<1 || size>512 || sendSequence_==UINT32_MAX)
            return false;
        unsigned char header[8]={2,static_cast<unsigned char>(party?1:0)};
        U32(header+2,++sendSequence_);
        header[6]=static_cast<unsigned char>(size>>8);
        header[7]=static_cast<unsigned char>(size);
        if(!Put(ssl_,header,sizeof(header)) || !Put(ssl_,packet,size)) {
            ready_=false;return false;
        }
        return true;
    }
    // Returns 1 frame, 0 when no full frame is ready, -1 on invalid/disconnect.
    int PollOpus(uint32_t& speaker,uint32_t& sequence,
                 std::array<unsigned char,512>& packet,uint16_t& size) {
        if(!ready_) return -1;
        if(receiveSize_<receiveBuffer_.size()) {
            int n=mbedtls_ssl_read(&ssl_,receiveBuffer_.data()+receiveSize_,
                                   receiveBuffer_.size()-receiveSize_);
            if(n>0) receiveSize_+=n;
            else if(n!=MBEDTLS_ERR_SSL_TIMEOUT && n!=MBEDTLS_ERR_SSL_WANT_READ &&
                    n!=MBEDTLS_ERR_SSL_WANT_WRITE) { ready_=false;return -1; }
        }
        if(receiveSize_<11) return 0;
        const unsigned char* header=receiveBuffer_.data();
        size=static_cast<uint16_t>((header[9]<<8)|header[10]);
        if(header[0]!=3 || size<1 || size>packet.size()) { ready_=false;return -1; }
        const size_t total=11+size;
        if(receiveSize_<total) return 0;
        speaker=ReadU32(header+1);sequence=ReadU32(header+5);
        if(!speaker || !sequence) { ready_=false;return -1; }
        for(size_t i=0;i<size;i++) packet[i]=receiveBuffer_[11+i];
        const size_t remaining=receiveSize_-total;
        for(size_t i=0;i<remaining;i++) receiveBuffer_[i]=receiveBuffer_[total+i];
        receiveSize_=remaining;
        return 1;
    }
    bool Ready() const { return ready_; }
    int LastError() const { return lastError_; }
};
