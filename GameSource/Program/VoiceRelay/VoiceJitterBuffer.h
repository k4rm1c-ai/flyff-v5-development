#pragma once
#include <array>
#include <cstdint>
#include <deque>
#include <map>

// Bounded per-speaker playout. Three missing 20 ms frames may be concealed by
// the Opus decoder; late/replayed frames and excessive gaps are discarded.
class VoiceJitterBuffer {
public:
    struct Output {
        uint32_t speaker=0,sequence=0;
        bool concealed=false;
        uint16_t size=0;
        std::array<unsigned char,512> packet{};
    };
private:
    struct Frame { uint32_t sequence;uint16_t size;std::array<unsigned char,512> packet; };
    struct Speaker {
        std::deque<Frame> frames;
        uint32_t expected=0;
        uint64_t dueMs=0;
        unsigned misses=0;
    };
    std::map<uint32_t,Speaker> speakers_;
public:
    bool Push(uint32_t speaker,uint32_t sequence,const unsigned char* packet,
              uint16_t size,uint64_t nowMs) {
        if(!speaker || !sequence || !packet || size<1 || size>512 ||
           (speakers_.size()>=16 && speakers_.find(speaker)==speakers_.end())) return false;
        auto& state=speakers_[speaker];
        if(!state.expected) { state.expected=sequence;state.dueMs=nowMs+40; }
        if(sequence<state.expected || sequence-state.expected>8 ||
           state.frames.size()>=8) return false;
        for(const auto& existing:state.frames)
            if(existing.sequence==sequence) return false;
        Frame frame{};frame.sequence=sequence;frame.size=size;
        for(size_t i=0;i<size;i++)frame.packet[i]=packet[i];
        auto it=state.frames.begin();
        while(it!=state.frames.end() && it->sequence<sequence) ++it;
        state.frames.insert(it,frame);
        return true;
    }
    bool Pop(uint64_t nowMs,Output& out) {
        for(auto& entry:speakers_) {
            auto& state=entry.second;
            if(!state.expected || state.dueMs>nowMs) continue;
            while(!state.frames.empty() && state.frames.front().sequence<state.expected)
                state.frames.pop_front();
            out={};out.speaker=entry.first;out.sequence=state.expected;
            if(!state.frames.empty() && state.frames.front().sequence==state.expected) {
                const Frame frame=state.frames.front();state.frames.pop_front();
                out.size=frame.size;out.packet=frame.packet;state.misses=0;
            } else {
                if(++state.misses>3) { state.expected=0;state.frames.clear();continue; }
                out.concealed=true;
            }
            ++state.expected;state.dueMs+=20;
            return true;
        }
        return false;
    }
    void Forget(uint32_t speaker) { speakers_.erase(speaker); }
    void Clear() { speakers_.clear(); }
};
