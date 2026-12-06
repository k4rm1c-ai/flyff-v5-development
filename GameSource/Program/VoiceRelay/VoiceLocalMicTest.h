#pragma once
#include "VoiceAudioDevice.h"
#include "VoiceClientCodec.h"
#include "VoiceLocalMicBuffer.h"

// Local codec loopback. Explicit GUI start only; no relay, disk file, token,
// socket or send callback. The worker closes hardware on timeout/focus loss.
class VoiceLocalMicTest {
public:
    enum State { Idle, Recording, Recorded, Playing, Failed };
private:
    VoiceLocalMicBuffer buffer_;
    std::atomic<State> state_{Idle};
    std::atomic<bool> cancel_{false};
    std::thread worker_;
    static bool Focused(HWND owner) { return owner && GetForegroundWindow()==owner && !IsIconic(owner); }
    void Join() { if(worker_.joinable())worker_.join(); }
    void Record(HWND owner) {
        VoiceClientCodec codec;
        VoiceAudioDevice device;
        if(cancel_ || !Focused(owner) || !codec.Open()) { state_=Failed;return; }
        // The deadline limits retention even when the UI is not rendering.
        const ULONGLONG deadline=GetTickCount64()+5000;
        if(!device.Start([&](const int16_t* pcm) {
            if(cancel_ || !Focused(owner) || GetTickCount64()>=deadline ||
               buffer_.Count()>=VoiceLocalMicBuffer::MaxFrames)return;
            unsigned char packet[VoiceClientCodec::MaxPacket]={};
            int16_t decoded[VoiceClientCodec::Samples]={};
            const int n=codec.Encode(pcm,packet);
            if(n>0 && codec.Decode(packet,n,decoded))buffer_.Append(decoded);
            SecureZeroMemory(decoded,sizeof(decoded));
            SecureZeroMemory(packet,sizeof(packet));
        })) { state_=Failed;return; }
        device.SetTransmit(true);
        while(!cancel_ && Focused(owner) && GetTickCount64()<deadline &&
              buffer_.Count()<VoiceLocalMicBuffer::MaxFrames && device.IsRunning())Sleep(5);
        device.SetTransmit(false);device.Stop();
        if(!Focused(owner)) { buffer_.Clear();state_=Idle;return; }
        state_=buffer_.Count()?Recorded:Failed;
    }
    void Playback(HWND owner) {
        VoiceAudioDevice device;
        if(cancel_ || !Focused(owner) || !device.StartPlayback()) { state_=Failed;return; }
        bool ok=true;
        for(size_t i=0;i<buffer_.Count() && !cancel_ && Focused(owner);++i) {
            const auto* frame=buffer_.At(i);
            if(!frame) { ok=false;break; }
            const ULONGLONG deadline=GetTickCount64()+100;
            while(!device.Play(frame->data())) {
                if(cancel_ || !Focused(owner) || GetTickCount64()>=deadline) { ok=false;break; }
                Sleep(2);
            }
            if(!ok)break;
            for(int tick=0;tick<10 && !cancel_ && Focused(owner);++tick)Sleep(2);
        }
        // Allow queued final PCM to drain, but cancel promptly if unfocused.
        if(ok)for(int i=0;i<80 && !cancel_ && Focused(owner);++i)Sleep(2);
        device.Stop();
        if(!Focused(owner)) {buffer_.Clear();state_=Idle;return;}
        state_=ok||cancel_?Recorded:Failed;
    }
public:
    VoiceLocalMicTest()=default;
    VoiceLocalMicTest(const VoiceLocalMicTest&)=delete;
    VoiceLocalMicTest& operator=(const VoiceLocalMicTest&)=delete;
    ~VoiceLocalMicTest(){ Clear(); }
    State GetState()const{return state_.load();}
    size_t Count()const{return buffer_.Count();}
    unsigned Peak()const{return buffer_.Peak();}
    bool StartRecord(HWND owner) {
        if(state_==Recording || state_==Playing || !Focused(owner))return false;
        Clear();cancel_=false;state_=Recording;
        try {worker_=std::thread(&VoiceLocalMicTest::Record,this,owner);}
        catch(...) {state_=Failed;return false;}
        return true;
    }
    bool StartPlayback(HWND owner) {
        if(state_!=Recorded || !Focused(owner) || !buffer_.Count())return false;
        Join();cancel_=false;state_=Playing;
        try {worker_=std::thread(&VoiceLocalMicTest::Playback,this,owner);}
        catch(...) {state_=Failed;return false;}
        return true;
    }
    void Stop() {cancel_=true;Join();}
    void Clear() {Stop();buffer_.Clear();state_=Idle;}
};
