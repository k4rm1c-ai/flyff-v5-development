#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <array>
#include <vector>
#include <cstring>
#pragma comment(lib,"crypt32.lib")

// World and the relay run as the same Windows service identity. The 256-bit
// control secret is stored as a CurrentUser DPAPI blob outside source; never
// as a literal, environment variable, or copied test certificate.
namespace VoiceServiceKey {
using Key=std::array<unsigned char,32>;
inline DATA_BLOB Entropy() {
    static unsigned char label[]={'F','V','5','-','v','o','i','c','e','-','c','o','n','t','r','o','l',2};
    DATA_BLOB blob={sizeof(label),label};
    return blob;
}
inline bool Protect(const Key& key,std::vector<unsigned char>& encrypted) {
    DATA_BLOB plain={static_cast<DWORD>(key.size()),
        const_cast<unsigned char*>(key.data())};
    DATA_BLOB entropy=Entropy(),output{};
    if(!CryptProtectData(&plain,L"FlyFF voice control v2",&entropy,nullptr,
                         nullptr,CRYPTPROTECT_UI_FORBIDDEN,&output)) return false;
    encrypted.assign(output.pbData,output.pbData+output.cbData);
    SecureZeroMemory(output.pbData,output.cbData);
    LocalFree(output.pbData);
    return true;
}
inline bool Unprotect(const unsigned char* encrypted,size_t size,Key& key) {
    key.fill(0);
    if(!encrypted || size<1 || size>4096) return false;
    DATA_BLOB input={static_cast<DWORD>(size),
        const_cast<unsigned char*>(encrypted)};
    DATA_BLOB entropy=Entropy(),output{};
    if(!CryptUnprotectData(&input,nullptr,&entropy,nullptr,nullptr,
                           CRYPTPROTECT_UI_FORBIDDEN,&output)) return false;
    bool valid=output.cbData==key.size();
    if(valid) std::memcpy(key.data(),output.pbData,key.size());
    SecureZeroMemory(output.pbData,output.cbData);
    LocalFree(output.pbData);
    return valid;
}
inline bool LoadFile(const wchar_t* path,Key& key) {
    key.fill(0);
    if(!path || !*path) return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,
                            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER length{};
    bool valid=GetFileSizeEx(file,&length)!=0 && length.QuadPart>0 &&
        length.QuadPart<=4096;
    std::vector<unsigned char> blob;
    if(valid) {
        blob.resize(static_cast<size_t>(length.QuadPart));
        DWORD read=0;
        valid=ReadFile(file,blob.data(),static_cast<DWORD>(blob.size()),&read,nullptr)!=0 &&
            read==blob.size();
    }
    CloseHandle(file);
    if(valid) valid=Unprotect(blob.data(),blob.size(),key);
    if(!blob.empty()) SecureZeroMemory(blob.data(),blob.size());
    return valid;
}
}
