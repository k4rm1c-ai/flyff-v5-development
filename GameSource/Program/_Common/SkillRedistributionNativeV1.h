#ifndef FV5_SKILL_REDISTRIBUTION_NATIVE_V1_H
#define FV5_SKILL_REDISTRIBUTION_NATIVE_V1_H
#include "SkillRedistributionV1.h"
#ifdef __11_MONTH_JOB_PRO
namespace SkillRedistributionV1 {
inline bool Prerequisite(CMover* mover,DWORD id,DWORD level) {
    if(id==NULL_ID)return true;
    LPSKILL skill=mover->GetSkill(id);
    return skill && skill->dwSkill==id && skill->dwLevel>=level;
}
inline bool Preview(CMover* mover,int slot,DWORD& cost) {
    cost=0;
    if(!mover || !mover->IsPro() || slot<MAX_JOB_SKILL || slot>=MAX_SKILL_JOB ||
       !mover->m_dwSkillPoint)return false;
    const SKILL& skill=mover->m_aJobSkill[slot];
    if(skill.dwSkill==NULL_ID || !skill.dwLevel || skill.dwLevel>=MAX_EXPSKILL-1)return false;
    const ItemProp* prop=prj.GetSkillProp(skill.dwSkill);
    const int ownerJob=slot<MAX_JOB_SKILL+MAX_EXPERT_SKILL?mover->GetJobBase():mover->GetJob();
    if(!prop || ownerJob<JOB_MERCENARY || ownerJob>=MAX_JOB ||
       prop->dwItemKind2!=(DWORD)ownerJob || prop->nLog==1 ||
       mover->GetLevel()<prop->dwReqDisLV || skill.dwLevel>=prop->dwExpertMax ||
       !Prerequisite(mover,prop->dwReSkill1,prop->dwReSkillLevel1) ||
       !Prerequisite(mover,prop->dwReSkill2,prop->dwReSkillLevel2))return false;
    const AddSkillProp* add=prj.GetAddSkillProp(prop->dwSubDefine,skill.dwLevel);
    if(!add)return false;
    uint32_t value=0;
    if(!Cost(skill.dwLevel,prop->dwExpertMax,MAX_EXPSKILL,
        prj.m_aExpSkill[skill.dwLevel+1],skill.dwExp,add->dwSkillExp,mover->m_dwSkillPoint,value))return false;
    cost=value;return true;
}
}
#endif
#endif
