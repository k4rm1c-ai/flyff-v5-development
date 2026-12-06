#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>

// Exactly five seconds of 20 ms mono frames. One producer, UI reads the
// count, and playback/clear occur only after the capture worker is joined.
class VoiceLocalMicBuffer {
public:
    static constexpr size_t Samples=320,MaxFrames=250;
    using Frame=std::array<int16_t,Samples>;
private:
    std::array<Frame,MaxFrames> pcm_{};
    std::atomic<size_t> count_{0};
    std::atomic<unsigned> peak_{0};
public:
    bool Append(const int16_t* samples) {
        const size_t n=count_.load(std::memory_order_relaxed);
        if(!samples || n>=MaxFrames)return false;
        std::memcpy(pcm_[n].data(),samples,sizeof(int16_t)*Samples);
        unsigned peak=peak_.load(std::memory_order_relaxed);
        for(size_t i=0;i<Samples;++i) {
            const int v=samples[i];
            const unsigned magnitude=static_cast<unsigned>(v<0?-v:v);
            if(magnitude>peak)peak=magnitude;
        }
        peak_.store(peak,std::memory_order_release);
        count_.store(n+1,std::memory_order_release);
        return true;
    }
    size_t Count()const { return count_.load(std::memory_order_acquire); }
    unsigned Peak()const { return peak_.load(std::memory_order_acquire); }
    const Frame* At(size_t n)const { return n<Count()?&pcm_[n]:nullptr; }
    void Clear() {
        // No active producer may exist at this point.
        volatile unsigned char* p=reinterpret_cast<volatile unsigned char*>(pcm_.data());
        for(size_t i=0;i<sizeof(pcm_);++i)p[i]=0;
        count_=0;peak_=0;
    }
    ~VoiceLocalMicBuffer(){Clear();}
};
