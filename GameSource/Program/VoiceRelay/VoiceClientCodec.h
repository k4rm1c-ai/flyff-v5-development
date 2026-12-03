#pragma once
#include "..\..\ThirdParty\opus\include\opus.h"
#include <array>
#include <cstdint>

// 20 ms, 16 kHz, mono PCM16 frames. The game never sends raw PCM on the wire.
class VoiceClientCodec {
    OpusEncoder* encoder_=nullptr;
    OpusDecoder* decoder_=nullptr;
public:
    static const int Samples=320;
    static const int MaxPacket=512;
    VoiceClientCodec()=default;
    VoiceClientCodec(const VoiceClientCodec&)=delete;
    VoiceClientCodec& operator=(const VoiceClientCodec&)=delete;
    ~VoiceClientCodec() { Close(); }
    bool Open() {
        Close();
        int error=OPUS_OK;
        encoder_=opus_encoder_create(16000,1,OPUS_APPLICATION_VOIP,&error);
        if(!encoder_ || error!=OPUS_OK) { Close();return false; }
        decoder_=opus_decoder_create(16000,1,&error);
        if(!decoder_ || error!=OPUS_OK ||
           opus_encoder_ctl(encoder_,OPUS_SET_BITRATE(24000))!=OPUS_OK) {
            Close();return false;
        }
        return true;
    }
    void Close() {
        if(encoder_) opus_encoder_destroy(encoder_);
        if(decoder_) opus_decoder_destroy(decoder_);
        encoder_=nullptr;decoder_=nullptr;
    }
    int Encode(const int16_t pcm[Samples],unsigned char packet[MaxPacket]) {
        return encoder_ ? opus_encode(encoder_,pcm,Samples,packet,MaxPacket) : 0;
    }
    bool Decode(const unsigned char* packet,int packetBytes,int16_t pcm[Samples]) {
        if(!decoder_ || !packet || packetBytes<1 || packetBytes>MaxPacket) return false;
        return opus_decode(decoder_,packet,packetBytes,pcm,Samples,0)==Samples;
    }
};
