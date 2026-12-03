#pragma once
#include "VoiceControlWire140.h"
#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <vector>

// Relay-only state. Every queued frame is checked again at delivery.
class RelayState142 {
public:
    struct Player { uint32_t owner=0, world=0, party=0, revision=0; uint64_t session=0; int32_t x=0,z=0; };
    struct Frame { uint32_t source=0, target=0; bool party=false; uint64_t atMs=0; std::vector<unsigned char> opus; };
    explicit RelayState142(const std::array<unsigned char,32>& key):key_(key){}
    void Disconnect() { players_.clear(); queue_.clear(); sequence_=0; connected_=false; }
    void Connect() { Disconnect(); connected_=true; }
    bool Apply(const VoiceControlWire140::SignedEvent& value) {
        if(!connected_ || !VoiceControlWire140::Verify(key_.data(),value,sequence_))return false;
        const auto& e=value.event;
        if(e.sequence!=sequence_+1) { Disconnect(); return false; } // gap requires a new snapshot
        auto it=players_.find(e.character);
        if(it!=players_.end() && (it->second.owner!=e.owner || it->second.session!=e.session ||
           it->second.revision!=e.revision))return false;
        // A route that changed and changed back must not revive old audio.
        for(auto q=queue_.begin();q!=queue_.end();) {
            if(q->source==e.character || q->target==e.character) {q=queue_.erase(q);++dropped_;}
            else ++q;
        }
        sequence_=e.sequence;
        if(e.kind==2)players_.erase(e.character);
        else players_[e.character]={e.owner,e.world,e.party,e.revision,e.session,e.xCentimeters,e.zCentimeters};
        return true;
    }
    bool Route(uint32_t source,uint32_t target,bool party) const {
        auto a=players_.find(source),b=players_.find(target);
        if(!connected_ || source==target || a==players_.end() || b==players_.end())return false;
        if(party)return a->second.party && a->second.party==b->second.party;
        int64_t dx=int64_t(a->second.x)-b->second.x,dz=int64_t(a->second.z)-b->second.z;
        if(dx < -2000 || dx > 2000 || dz < -2000 || dz > 2000)return false;
        return a->second.owner==b->second.owner &&
            a->second.world==b->second.world && dx*dx+dz*dz<=2000LL*2000LL;
    }
    bool SessionMatches(uint32_t character,uint32_t owner,uint64_t session,uint32_t revision) const {
        auto it=players_.find(character);
        return connected_ && it!=players_.end() && it->second.owner==owner &&
            it->second.session==session && it->second.revision==revision;
    }
    bool Lookup(uint32_t character,Player& out) const {
        auto it=players_.find(character);
        if(!connected_ || it==players_.end()) return false;
        out=it->second;
        return true;
    }
    bool Queue(uint32_t source,uint32_t target,bool party,uint64_t now,const std::vector<unsigned char>& opus) {
        if(opus.empty() || opus.size()>512 || !Route(source,target,party))return false;
        if(queue_.size()>=16) { queue_.pop_front();++dropped_; }
        queue_.push_back({source,target,party,now,opus});return true;
    }
    bool Deliver(uint64_t now,Frame& out) {
        while(!queue_.empty()) {
            Frame f=std::move(queue_.front());queue_.pop_front();
            if(now>=f.atMs && now-f.atMs<=200 && Route(f.source,f.target,f.party)) { out=std::move(f);return true; }
            ++dropped_;
        }return false;
    }
    size_t Queued() const{return queue_.size();}
    uint32_t Dropped() const{return dropped_;}
    bool Connected() const{return connected_;}
private:
    std::array<unsigned char,32> key_;
    std::map<uint32_t,Player> players_;
    std::deque<Frame> queue_;
    uint32_t sequence_=0,dropped_=0;
    bool connected_=false;
};
