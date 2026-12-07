#ifndef FV5_QUEST_V15_COMPAT_V1_H
#define FV5_QUEST_V15_COMPAT_V1_H
#include <stdint.h>
#include <vector>
#include <algorithm>
namespace QuestV15CompatV1 {
enum Category { Scenario=0, Normal=1, Request=2, Event=3 };
enum Group { All=0, Current=1, Completed=2 };
// Adapt the actual V5 quest headers; V15 root constants do not exist here.
inline Category CategoryFor(unsigned id,unsigned head){
    if((head>=995&&head<=999)||(id>=995&&id<=999))return Scenario;
    if(head==1999||head==505||id==1999||id==505)return Request;
    if(id==47||id==51||id==52)return Event;
    return Normal;
}
inline bool Include(int group,bool active,bool completed){
    return (active&&group!=Completed)||(completed&&group!=Current);
}
struct Track {
    uint32_t owner=0;
    std::vector<unsigned> ids;
    void SetOwner(uint32_t id){if(id!=owner){owner=id;ids.clear();}}
    bool Has(unsigned id)const{return std::find(ids.begin(),ids.end(),id)!=ids.end();}
    bool Toggle(unsigned id,bool active){
        auto it=std::find(ids.begin(),ids.end(),id);
        if(it!=ids.end()){ids.erase(it);return true;}
        if(!owner||!id||!active||ids.size()>=5)return false;
        ids.push_back(id);return true;
    }
    template<class Active> void Prune(Active active){
        ids.erase(std::remove_if(ids.begin(),ids.end(),[&](unsigned id){return !active(id);}),ids.end());
    }
};
inline Track& Tracked(){static Track t;return t;}
}
#endif
