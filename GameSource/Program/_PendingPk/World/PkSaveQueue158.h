#ifndef V5_PK_SAVE_QUEUE_158_H
#define V5_PK_SAVE_QUEUE_158_H
#include <map>
#include <deque>
#include <vector>
#include <string.h>
namespace PkSaveQueue158 {
enum Outcome { APPLIED=1, EXACT_DUPLICATE=2, STALE=3, NOT_READY=5 };
struct Job {
    BYTE uuid[16]; std::vector<BYTE> packet; size_t revisionOffset;
    Job(const BYTE id[16],const BYTE* data,size_t size,size_t offset):packet(data,data+size),revisionOffset(offset){ memcpy(uuid,id,16); }
};
struct Player {
    ULONGLONG revision; bool known,inFlight,blocked; std::deque<Job> jobs;
    Player():revision(0),known(false),inFlight(false),blocked(false){}
};
class Queue {
    std::map<DWORD,Player> players;
public:
    bool Seed(DWORD id,ULONGLONG revision){
        if(!id || revision>0x7fffffffffffffffULL)return false;
        Player& p=players[id]; if(p.inFlight || !p.jobs.empty() || (p.known && revision<p.revision))return false;
        p.revision=revision;p.known=true;p.blocked=false;return true;
    }
    bool Enqueue(DWORD id,const BYTE uuid[16],const BYTE* bytes,size_t size,size_t revisionOffset){
        std::map<DWORD,Player>::iterator it=players.find(id);
        if(it==players.end()||!it->second.known||it->second.blocked||!uuid||!bytes||size<16||size>1048576||revisionOffset+sizeof(ULONGLONG)>size||it->second.jobs.size()>=32)return false;
        Player& p=it->second;
        for(size_t i=0;i<p.jobs.size();++i)if(memcmp(p.jobs[i].uuid,uuid,16)==0)return false;
        p.jobs.push_back(Job(uuid,bytes,size,revisionOffset));return true;
    }
    bool Next(DWORD id,std::vector<BYTE>& packet){
        std::map<DWORD,Player>::iterator it=players.find(id);
        if(it==players.end())return false;Player& p=it->second;
        if(!p.known||p.blocked||p.inFlight||p.jobs.empty())return false;
        Job& j=p.jobs.front();memcpy(&j.packet[j.revisionOffset],&p.revision,sizeof(p.revision));
        p.inFlight=true;packet=j.packet;return true;
    }
    bool Retry(DWORD id,std::vector<BYTE>& packet){
        std::map<DWORD,Player>::iterator it=players.find(id);
        if(it==players.end()||it->second.blocked||!it->second.inFlight||it->second.jobs.empty())return false;
        packet=it->second.jobs.front().packet;return true;
    }
    bool Ack(DWORD id,const BYTE uuid[16],DWORD outcome,ULONGLONG revision,bool committed,bool retired,std::vector<BYTE>& next){
        std::map<DWORD,Player>::iterator it=players.find(id);
        if(it==players.end()||!uuid)return false;Player& p=it->second;
        if(!p.inFlight||p.jobs.empty()||memcmp(p.jobs.front().uuid,uuid,16)!=0)return false;
        if(outcome==NOT_READY || outcome==STALE){p.blocked=true;return false;}
        if(!committed||!retired)return false;
        if(outcome==APPLIED||outcome==EXACT_DUPLICATE){
            if(p.revision>=0x7ffffffffffffffeULL || revision!=p.revision+1){p.blocked=true;return false;}
            p.revision=revision;p.jobs.pop_front();p.inFlight=false;
            return Next(id,next);
        }
        if(outcome==STALE){p.blocked=true;return false;}
        return false;
    }
    bool ReadyRevision(DWORD id,ULONGLONG& revision) const {
        std::map<DWORD,Player>::const_iterator it=players.find(id);
        if(it==players.end()||!it->second.known||it->second.blocked||it->second.inFlight||!it->second.jobs.empty())return false;
        revision=it->second.revision;return true;
    }
    bool HasPending(DWORD id) const {std::map<DWORD,Player>::const_iterator it=players.find(id);return it!=players.end()&&!it->second.jobs.empty();}
    bool Empty() const {for(std::map<DWORD,Player>::const_iterator it=players.begin();it!=players.end();++it)if(it->second.inFlight||!it->second.jobs.empty())return false;return true;}
    bool IsBlocked(DWORD id) const {std::map<DWORD,Player>::const_iterator it=players.find(id);return it!=players.end()&&it->second.blocked;}
};
}
#endif
