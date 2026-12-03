#include "VoiceServiceKey.h"
#include <bcrypt.h>
#include <cassert>
#include <cstdio>
int main() {
    VoiceServiceKey::Key key{},restored{};
    assert(BCryptGenRandom(nullptr,key.data(),static_cast<ULONG>(key.size()),
                           BCRYPT_USE_SYSTEM_PREFERRED_RNG)==0);
    std::vector<unsigned char> blob;
    assert(VoiceServiceKey::Protect(key,blob));
    assert(!blob.empty() && blob.size()<=4096);
    assert(VoiceServiceKey::Unprotect(blob.data(),blob.size(),restored));
    assert(key==restored);
    blob[blob.size()/2]^=1;
    assert(!VoiceServiceKey::Unprotect(blob.data(),blob.size(),restored));
    SecureZeroMemory(key.data(),key.size());
    puts("PASS: CurrentUser DPAPI voice key roundtrip and tamper rejection");
}
