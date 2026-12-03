#include "VoiceServiceKey.h"
#include <bcrypt.h>
#include <cstdio>

// Run once as the dedicated World/relay Windows identity. Never prints the
// secret, never overwrites an existing key, and never stores plaintext.
int wmain(int argc,wchar_t** argv) {
    if(argc!=2 || !argv[1] || !*argv[1]) return 2;
    VoiceServiceKey::Key key{};
    if(BCryptGenRandom(nullptr,key.data(),static_cast<ULONG>(key.size()),
                       BCRYPT_USE_SYSTEM_PREFERRED_RNG)!=0) return 3;
    std::vector<unsigned char> encrypted;
    if(!VoiceServiceKey::Protect(key,encrypted)) {
        SecureZeroMemory(key.data(),key.size());return 4;
    }
    SecureZeroMemory(key.data(),key.size());
    HANDLE file=CreateFileW(argv[1],GENERIC_WRITE,0,nullptr,CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) return 5;
    DWORD written=0;
    bool okay=WriteFile(file,encrypted.data(),static_cast<DWORD>(encrypted.size()),
                        &written,nullptr)!=0 && written==encrypted.size() &&
        FlushFileBuffers(file)!=0;
    CloseHandle(file);
    SecureZeroMemory(encrypted.data(),encrypted.size());
    if(!okay) return 6;
    puts("Protected voice service key created for this Windows identity.");
    return 0;
}
