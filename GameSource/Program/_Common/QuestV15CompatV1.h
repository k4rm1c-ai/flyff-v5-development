#ifndef FV5_QUEST_V15_COMPAT_V1_H
#define FV5_QUEST_V15_COMPAT_V1_H
#include <stdint.h>
#include <vector>
#include <algorithm>
#include <string>
#include <cstdio>
namespace QuestV15CompatV1 {
enum Category { Scenario=0, Normal=1, Request=2, Event=3 };
enum Group { All=0, Current=1, Completed=2, Available=3 };
// Adapt the actual V5 quest headers; V15 root constants do not exist here.
inline Category CategoryFor(unsigned id,unsigned head){
    if((head>=995&&head<=999)||(id>=995&&id<=999))return Scenario;
    if(head==1999||head==505||id==1999||id==505)return Request;
    if(id==47||id==51||id==52)return Event;
    return Normal;
}
inline bool Include(int group,bool active,bool completed,bool available=false){
    if(group==All)return active||completed||available;
    if(group==Current)return active;
    if(group==Completed)return completed;
    return group==Available&&available&&!active&&!completed;
}
inline std::string Number(uint64_t value){
    std::string text;
    unsigned digits=0;
    do{if(digits&&digits%3==0)text.insert(text.begin(),',');
        text.insert(text.begin(),(char)('0'+value%10));value/=10;++digits;
    }while(value);
    return text;
}
inline std::string Reward(const char* label,uint64_t lo,uint64_t hi){
    if(!lo||hi<lo)return std::string();
    std::string result=std::string(label)+": "+Number(lo);
    if(hi!=lo)result+=" - "+Number(hi);
    return result+"\n";
}
inline uint64_t UsableExp(uint64_t reward,uint64_t pxp,uint64_t pxpMax){
    const uint64_t missing=pxp<pxpMax?pxpMax-pxp:0;
    return reward>missing?reward-missing:0;
}
inline std::string Percent(uint64_t usable,uint64_t levelMax){
    if(!levelMax)return "n/a";
    char text[64]={};
    const double pct=100.0*(double)usable/(double)levelMax;
    if(pct>0.0&&pct<0.01)return "<0.01%";
    std::snprintf(text,sizeof(text),"%.2f%%",pct);
    return text;
}
inline std::string ExpReward(uint64_t lo,uint64_t hi,int level,uint64_t levelMax,
                             uint64_t pxp,uint64_t pxpMax,bool capped){
    std::string result=Reward("EXP",lo,hi);
    if(result.empty()||level<=0)return result;
    if(capped)return result+"Level EXP: capped\n";
    if(!levelMax)return result;
    char prefix[64]={};
    std::snprintf(prefix,sizeof(prefix),"Lv. %d equivalent: +",level);
    result+=prefix;result+=Percent(UsableExp(lo,pxp,pxpMax),levelMax);
    if(hi!=lo)result+=" to +"+Percent(UsableExp(hi,pxp,pxpMax),levelMax);
    result+="\n";
    if(pxp<pxpMax)result+="After PXP recovery\n";
    return result;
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
