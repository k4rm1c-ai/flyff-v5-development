#include "VoiceClientCodec.h"
#include <array>
#include <cassert>
#include <cstdio>

int main() {
    VoiceClientCodec codec;
    assert(codec.Open());
    std::array<int16_t,VoiceClientCodec::Samples> pcm{},decoded{};
    std::array<unsigned char,VoiceClientCodec::MaxPacket> packet{};
    for(int frame=0;frame<100;frame++) {
        for(int i=0;i<VoiceClientCodec::Samples;i++)
            pcm[i]=static_cast<int16_t>(((frame*VoiceClientCodec::Samples+i)%160)-80);
        int bytes=codec.Encode(pcm.data(),packet.data());
        assert(bytes>0 && bytes<=VoiceClientCodec::MaxPacket);
        assert(codec.Decode(packet.data(),bytes,decoded.data()));
    }
    assert(!codec.Decode(packet.data(),0,decoded.data()));
    assert(!codec.Decode(packet.data(),VoiceClientCodec::MaxPacket+1,decoded.data()));
    puts("PASS: Original Win32 Opus encode/decode 100 x 20 ms frames, invalid lengths rejected");
}
