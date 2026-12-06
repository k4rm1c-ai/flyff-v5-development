#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <functional>
#include <thread>
#pragma comment(lib,"winmm.lib")

// Device I/O only. The owner encodes captured PCM with VoiceClientCodec and
// submits decoded PCM for playback. No game or network call runs in a WinMM
// callback. Transmit starts disabled and is controlled by push-to-talk.
class VoiceAudioDevice {
public:
    static const int Samples=320;
    using CaptureHandler=std::function<void(const int16_t[Samples])>;
private:
    static const int Buffers=8;
    struct CaptureBlock {
        WAVEHDR header{};
        std::array<int16_t,Samples> pcm{};
        std::atomic<int> state{0};
    };
    struct PlaybackBlock {
        WAVEHDR header{};
        std::array<int16_t,Samples> pcm{};
        std::atomic<int> state{0};
    };
    HWAVEIN input_=nullptr;
    HWAVEOUT output_=nullptr;
    std::array<CaptureBlock,Buffers> capture_{};
    std::array<PlaybackBlock,Buffers> playback_{};
    CaptureHandler handler_;
    std::atomic<bool> running_{false},transmit_{false};
    std::thread worker_;
    static void CALLBACK CaptureCallback(HWAVEIN,UINT message,DWORD_PTR owner,
                                          DWORD_PTR header,DWORD_PTR) {
        if(message!=WIM_DATA || !owner || !header) return;
        VoiceAudioDevice* self=reinterpret_cast<VoiceAudioDevice*>(owner);
        for(auto& block:self->capture_) if(&block.header==reinterpret_cast<WAVEHDR*>(header)) {
            block.state.store(1,std::memory_order_release);return;
        }
    }
    static void CALLBACK PlaybackCallback(HWAVEOUT,UINT message,DWORD_PTR owner,
                                           DWORD_PTR header,DWORD_PTR) {
        if(message!=WOM_DONE || !owner || !header) return;
        VoiceAudioDevice* self=reinterpret_cast<VoiceAudioDevice*>(owner);
        for(auto& block:self->playback_) if(&block.header==reinterpret_cast<WAVEHDR*>(header)) {
            block.state.store(0,std::memory_order_release);return;
        }
    }
    static WAVEFORMATEX Format() {
        WAVEFORMATEX format{};
        format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=1;
        format.nSamplesPerSec=16000;format.wBitsPerSample=16;
        format.nBlockAlign=sizeof(int16_t);format.nAvgBytesPerSec=32000;
        return format;
    }
    bool OpenPlayback() {
        WAVEFORMATEX format=Format();
        if(waveOutOpen(&output_,WAVE_MAPPER,&format,
            reinterpret_cast<DWORD_PTR>(&PlaybackCallback),reinterpret_cast<DWORD_PTR>(this),
            CALLBACK_FUNCTION)!=MMSYSERR_NOERROR) { output_=nullptr;return false; }
        for(auto& block:playback_) {
            block.header.lpData=reinterpret_cast<LPSTR>(block.pcm.data());
            block.header.dwBufferLength=Samples*sizeof(int16_t);
            if(waveOutPrepareHeader(output_,&block.header,sizeof(block.header))!=MMSYSERR_NOERROR)
                return false;
        }
        return true;
    }
    void CaptureWorker() {
        while(running_.load(std::memory_order_acquire)) {
            for(auto& block:capture_) {
                int expected=1;
                if(!block.state.compare_exchange_strong(expected,2,
                    std::memory_order_acq_rel)) continue;
                if(transmit_.load(std::memory_order_acquire) &&
                   block.header.dwBytesRecorded==Samples*sizeof(int16_t) && handler_)
                    handler_(block.pcm.data());
                block.header.dwBytesRecorded=0;
                block.state.store(0,std::memory_order_release);
                if(waveInAddBuffer(input_,&block.header,sizeof(block.header))!=MMSYSERR_NOERROR)
                    running_.store(false,std::memory_order_release);
            }
            Sleep(2);
        }
    }
public:
    VoiceAudioDevice()=default;
    VoiceAudioDevice(const VoiceAudioDevice&)=delete;
    VoiceAudioDevice& operator=(const VoiceAudioDevice&)=delete;
    ~VoiceAudioDevice() { Stop(); }
    bool Start(CaptureHandler handler) {
        if(running_ || worker_.joinable() || input_ || output_ || !handler || waveInGetNumDevs()==0 || waveOutGetNumDevs()==0) return false;
        handler_=handler;
        WAVEFORMATEX format=Format();
        if(waveInOpen(&input_,WAVE_MAPPER,&format,
            reinterpret_cast<DWORD_PTR>(&CaptureCallback),reinterpret_cast<DWORD_PTR>(this),
            CALLBACK_FUNCTION)!=MMSYSERR_NOERROR) { input_=nullptr;return false; }
        if(!OpenPlayback()) { Stop();return false; }
        for(auto& block:capture_) {
            block.header.lpData=reinterpret_cast<LPSTR>(block.pcm.data());
            block.header.dwBufferLength=Samples*sizeof(int16_t);
            if(waveInPrepareHeader(input_,&block.header,sizeof(block.header))!=MMSYSERR_NOERROR ||
               waveInAddBuffer(input_,&block.header,sizeof(block.header))!=MMSYSERR_NOERROR) {
                Stop();return false;
            }
        }
        running_=true;
        try { worker_=std::thread(&VoiceAudioDevice::CaptureWorker,this); }
        catch(...) { Stop();return false; }
        if(waveInStart(input_)!=MMSYSERR_NOERROR) { Stop();return false; }
        return true;
    }
    // Test playback opens only an output device and never enables capture.
    bool StartPlayback() {
        if(running_ || worker_.joinable() || input_ || output_ || waveOutGetNumDevs()==0)return false;
        if(!OpenPlayback()) { Stop();return false; }
        transmit_=false;running_=true;return true;
    }
    bool IsRunning() const { return running_.load(); }
    void SetTransmit(bool active) { transmit_.store(active,std::memory_order_release); }
    bool Play(const int16_t pcm[Samples]) {
        if(!running_ || !output_ || !pcm) return false;
        for(auto& block:playback_) {
            int expected=0;
            if(block.state.compare_exchange_strong(expected,1)) {
                std::memcpy(block.pcm.data(),pcm,Samples*sizeof(int16_t));
                block.header.dwBufferLength=Samples*sizeof(int16_t);
                if(waveOutWrite(output_,&block.header,sizeof(block.header))==MMSYSERR_NOERROR)
                    return true;
                block.state=0;
                return false;
            }
        }
        return false;
    }
    void Stop() {
        transmit_=false;running_=false;
        // The capture worker must finish before WinMM resets queued headers.
        // Otherwise it may requeue a buffer after reset during shutdown.
        if(worker_.joinable()) worker_.join();
        if(input_) { waveInStop(input_);waveInReset(input_); }
        if(output_) waveOutReset(output_);
        if(input_) {
            for(auto& block:capture_) if(block.header.dwFlags&WHDR_PREPARED)
                waveInUnprepareHeader(input_,&block.header,sizeof(block.header));
            waveInClose(input_);input_=nullptr;
        }
        if(output_) {
            for(auto& block:playback_) if(block.header.dwFlags&WHDR_PREPARED)
                waveOutUnprepareHeader(output_,&block.header,sizeof(block.header));
            waveOutClose(output_);output_=nullptr;
        }
        handler_={};
        for(auto& block:capture_) {
            SecureZeroMemory(block.pcm.data(),sizeof(int16_t)*Samples);
            block.header={};block.state=0;
        }
        for(auto& block:playback_) {
            SecureZeroMemory(block.pcm.data(),sizeof(int16_t)*Samples);
            block.header={};block.state=0;
        }
    }
};
