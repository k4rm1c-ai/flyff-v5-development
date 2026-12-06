#pragma once
#include "VoiceNeuzAudioSession.h"
#include "VoiceTlsClient.h"
#include <array>
#include <atomic>
#include <deque>
#include <mutex>
#include <set>
#include <string>
#include <thread>

// The only thread that touches TLS. Mic capture enqueues Opus; relay frames
// pass through bounded jitter/PLC before speaker playback. Starts muted.
class VoiceNeuzRelayWorker {
public:
    enum State { Off=0,Connecting=1,Active=2,Failed=3 };
    struct Config {
        std::string host,port,serverName,caFile;
        uint32_t character=0;
        std::array<unsigned char,16> token{};
    };
private:
    struct Outbound { uint16_t size=0;std::array<unsigned char,512> packet{}; };
    VoiceNeuzAudioSession audio_;
    VoiceTlsClient tls_;
    std::thread thread_;
    std::mutex queueMutex_,muteMutex_;
    std::deque<Outbound> outgoing_;
    std::set<uint32_t> muted_;
    std::atomic<bool> running_{false},ptt_{false},party_{true};
    std::atomic<State> state_{Off};
    void Run(Config config) {
        if(!tls_.Connect(config.host.c_str(),config.port.c_str(),
                         config.serverName.c_str(),config.caFile.c_str(),
                         config.character,config.token)) {
            state_=Failed;running_=false;return;
        }
        SecureZeroMemory(config.token.data(),config.token.size());
        if(!running_ || !audio_.Start([this](const unsigned char* packet,int size) {
            if(!running_ || size<1 || size>512) return;
            Outbound frame{};frame.size=static_cast<uint16_t>(size);
            for(int i=0;i<size;i++) frame.packet[i]=packet[i];
            std::lock_guard<std::mutex> guard(queueMutex_);
            if(outgoing_.size()>=16) outgoing_.pop_front();
            outgoing_.push_back(frame);
        })) { tls_.Close();state_=Failed;running_=false;return; }
        audio_.SetPushToTalk(ptt_);
        state_=Active;
        while(running_) {
            Outbound outbound{};
            {
                std::lock_guard<std::mutex> guard(queueMutex_);
                if(!outgoing_.empty()) {
                    outbound=outgoing_.front();outgoing_.pop_front();
                }
            }
            if(outbound.size && !tls_.SendOpus(party_,outbound.packet.data(),outbound.size))
                break;
            uint32_t speaker=0,sequence=0;uint16_t size=0;
            std::array<unsigned char,512> packet{};
            const int result=tls_.PollOpus(speaker,sequence,packet,size);
            if(result<0) break;
            if(result>0) {
                bool blocked=false;
                {
                    std::lock_guard<std::mutex> guard(muteMutex_);
                    blocked=muted_.count(speaker)!=0;
                }
                if(!blocked) audio_.QueueReceived(speaker,sequence,packet.data(),
                                                  size,GetTickCount64());
            }
            audio_.PumpReceived(GetTickCount64());
            Sleep(2);
        }
        audio_.Stop();tls_.Close();
        state_=running_?Failed:Off;
        running_=false;
    }
public:
    VoiceNeuzRelayWorker()=default;
    VoiceNeuzRelayWorker(const VoiceNeuzRelayWorker&)=delete;
    VoiceNeuzRelayWorker& operator=(const VoiceNeuzRelayWorker&)=delete;
    ~VoiceNeuzRelayWorker() { Stop(); }
    bool Start(const Config& config) {
        if(running_ || thread_.joinable() || !config.character ||
           config.host.empty() || config.port.empty() ||
           config.serverName.empty() || config.caFile.empty()) return false;
        // The player can choose Nearby before the asynchronous bind grant
        // starts this worker. Keep that routing choice across Start().
        running_=true;ptt_=false;state_=Connecting;
        thread_=std::thread(&VoiceNeuzRelayWorker::Run,this,config);
        return true;
    }
    void Stop() {
        ptt_=false;audio_.SetPushToTalk(false);running_=false;
        if(thread_.joinable()) thread_.join();
        {
            std::lock_guard<std::mutex> guard(queueMutex_);
            outgoing_.clear();
        }
        {
            std::lock_guard<std::mutex> guard(muteMutex_);
            muted_.clear();
        }
        state_=Off;
    }
    void SetPushToTalk(bool held) { ptt_=held;audio_.SetPushToTalk(held); }
    void SetPartyMode(bool party) { party_=party; }
    bool IsPartyMode() const { return party_.load(); }
    void SetMuted(uint32_t speaker,bool mute) {
        std::lock_guard<std::mutex> guard(muteMutex_);
        if(mute) muted_.insert(speaker); else muted_.erase(speaker);
        if(mute) audio_.ForgetSpeaker(speaker);
    }
    State GetState() const { return state_; }
};
