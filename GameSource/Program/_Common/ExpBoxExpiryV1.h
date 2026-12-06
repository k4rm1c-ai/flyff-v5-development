#ifndef FV5_EXP_BOX_EXPIRY_V1_H
#define FV5_EXP_BOX_EXPIRY_V1_H
#include <stdint.h>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
namespace ExpBoxExpiryV1 {
// Absolute UTC milliseconds since the Windows FILETIME epoch (1601).
// SQL uses the death SAVE_IDEMPOTENCY_V2 recorded timestamp. No per-session
// uptime or guessed creation time. A durable FVS2 filename preserves the
// database publisher's admission time across replay without changing bytes.
static const uint64_t LifetimeMs=30ULL*60*1000;
inline bool Active(uint64_t deadline,uint64_t now) {
    return deadline!=0 && now!=0 && now<deadline;
}
inline bool CanAdmit(uint64_t created,uint64_t admitted,uint64_t now) {
    return created && admitted>=created && admitted<=now &&
        created<=UINT64_MAX-LifetimeMs && admitted<created+LifetimeMs;
}
inline int Hex(char c) {
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}
inline bool AdmissionMs(const std::string& path,uint64_t& result) {
    result=0;
    const std::string prefix="PendingSavesV2\\";
    if(path.size()!=prefix.size()+16+1+32+5 ||
       path.compare(0,prefix.size(),prefix)!=0 ||
       path[prefix.size()+16]!='-' ||
       path.compare(path.size()-5,5,".fvs2")!=0)return false;
    uint64_t stamp=0;
    for(size_t i=0;i<16;++i) {
        const int n=Hex(path[prefix.size()+i]);
        if(n<0)return false;
        stamp=(stamp<<4)|static_cast<unsigned>(n);
    }
    bool id=false;
    for(size_t i=0;i<32;++i) {
        const int n=Hex(path[prefix.size()+17+i]);
        if(n<0)return false;
        id=id||n!=0;
    }
    if(!id || stamp<10000)return false;
    result=stamp/10000;return result!=0;
}
#ifdef _WIN32
inline uint64_t UtcNowMs() {
    FILETIME time;GetSystemTimeAsFileTime(&time);
    return ((static_cast<uint64_t>(time.dwHighDateTime)<<32)|time.dwLowDateTime)/10000;
}
#endif
}
#endif
