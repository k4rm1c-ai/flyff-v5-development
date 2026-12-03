#pragma once
#include "VoiceAudioDevice.h"
#include "VoiceClientCodec.h"
#include "VoiceJitterBuffer.h"
#include <functional>
#include <map>
#include <mutex>
#include <set>

// Neuz-side audio path. The send callback must be bound to an authenticated,
// encrypted relay connection before Start can succeed. Defaults to PTT off.
class VoiceNeuzAudioSession {
public:
    using SendFrame=std::function<void(const unsigned char*,int)>;
private:
    VoiceAudioDevice device_;
    VoiceClientCodec encoder_;
    std::map<uint32_t,OpusDecoder*> speakers_;
    VoiceJitterBuffer jitter_;
    std::mutex sessionMutex_;
    std::mutex codecMutex_;
    SendFrame send_;
    bool started_=false;
public:
    VoiceNeuzAudioSession()=default;
    VoiceNeuzAudioSession(const VoiceNeuzAudioSession&)=delete;
    VoiceNeuzAudioSession& operator=(const VoiceNeuzAudioSession&)=delete;
    ~VoiceNeuzAudioSession() { Stop(); }
    bool Start(SendFrame authenticatedRelaySend) {
        std::lock_guard<std::mutex> session(sessionMutex_);
        if(started_ || !authenticatedRelaySend || !encoder_.Open()) return false;
        send_=authenticatedRelaySend;
        if(!device_.Start([this](const int16_t pcm[VoiceAudioDevice::Samples]) {
            unsigned char packet[VoiceClientCodec::MaxPacket];
            std::lock_guard<std::mutex> guard(codecMutex_);
            const int bytes=encoder_.Encode(pcm,packet);
            if(bytes>0 && send_) send_(packet,bytes);
        })) { send_={};encoder_.Close();return false; }
        started_=true;
        return true;
    }
    void SetPushToTalk(bool held) {
        std::lock_guard<std::mutex> session(sessionMutex_);
        device_.SetTransmit(started_ && held);
    }
    bool Receive(uint32_t speaker,const unsigned char* packet,int bytes) {
        std::lock_guard<std::mutex> session(sessionMutex_);
        if(!started_ || !speaker || !packet || bytes<1 ||
           bytes>VoiceClientCodec::MaxPacket) return false;
        int16_t pcm[VoiceClientCodec::Samples];
        {
            std::lock_guard<std::mutex> guard(codecMutex_);
            auto it=speakers_.find(speaker);
            if(it==speakers_.end()) {
                if(speakers_.size()>=16) return false;
                int error=OPUS_OK;
                OpusDecoder* decoder=opus_decoder_create(16000,1,&error);
                if(!decoder || error!=OPUS_OK) return false;
                it=speakers_.emplace(speaker,decoder).first;
            }
            if(opus_decode(it->second,packet,bytes,pcm,
                           VoiceClientCodec::Samples,0)!=VoiceClientCodec::Samples)
                return false;
        }
        return device_.Play(pcm);
    }
    bool QueueReceived(uint32_t speaker,uint32_t sequence,const unsigned char* packet,
                       uint16_t bytes,uint64_t nowMs) {
        std::lock_guard<std::mutex> session(sessionMutex_);
        return started_ && jitter_.Push(speaker,sequence,packet,bytes,nowMs);
    }
    void PumpReceived(uint64_t nowMs) {
        std::lock_guard<std::mutex> session(sessionMutex_);
        if(!started_) return;
        VoiceJitterBuffer::Output frame{};
        std::array<int32_t,VoiceClientCodec::Samples> mixed{};
        std::set<uint32_t> heard;
        bool any=false;
        for(int count=0;count<16 && jitter_.Pop(nowMs,frame);count++) {
            if(!heard.insert(frame.speaker).second) continue;
            int16_t pcm[VoiceClientCodec::Samples]{};
            bool decoded=false;
            {
                std::lock_guard<std::mutex> guard(codecMutex_);
                auto it=speakers_.find(frame.speaker);
                if(it==speakers_.end()) {
                    if(frame.concealed || speakers_.size()>=16) continue;
                    int error=OPUS_OK;
                    OpusDecoder* decoder=opus_decoder_create(16000,1,&error);
                    if(!decoder || error!=OPUS_OK) continue;
                    it=speakers_.emplace(frame.speaker,decoder).first;
                }
                decoded=opus_decode(it->second,frame.concealed?nullptr:frame.packet.data(),
                    frame.concealed?0:frame.size,pcm,VoiceClientCodec::Samples,0)==
                    VoiceClientCodec::Samples;
            }
            if(decoded) {
                any=true;
                for(int i=0;i<VoiceClientCodec::Samples;i++) mixed[i]+=pcm[i];
            }
        }
        if(any) {
            int16_t output[VoiceClientCodec::Samples];
            for(int i=0;i<VoiceClientCodec::Samples;i++) {
                const int32_t value=mixed[i];
                output[i]=static_cast<int16_t>(value>32767?32767:
                    (value< -32768?-32768:value));
            }
            device_.Play(output);
        }
    }
    void ForgetSpeaker(uint32_t speaker) {
        std::lock_guard<std::mutex> session(sessionMutex_);
        jitter_.Forget(speaker);
        std::lock_guard<std::mutex> guard(codecMutex_);
        auto it=speakers_.find(speaker);
        if(it!=speakers_.end()) { opus_decoder_destroy(it->second);speakers_.erase(it); }
    }
    void Stop() {
        std::lock_guard<std::mutex> session(sessionMutex_);
        device_.SetTransmit(false);
        device_.Stop();
        std::lock_guard<std::mutex> guard(codecMutex_);
        for(auto& speaker:speakers_) opus_decoder_destroy(speaker.second);
        speakers_.clear();jitter_.Clear();send_={};encoder_.Close();started_=false;
    }
};
