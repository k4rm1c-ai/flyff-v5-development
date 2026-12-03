#ifndef JOB_SCROLL_ELIGIBILITY148_H
#define JOB_SCROLL_ELIGIBILITY148_H
namespace JobScrollEligibility148 {
inline bool Allow(bool hasScroll,int count,bool isExpert,bool isPro,
                  int currentJob,int targetJob,int level) {
    if(!hasScroll || count<1 || level<MAX_JOB_LEVEL || level>MAX_LEVEL || currentJob==targetJob)
        return false;
    if(isExpert)return targetJob>=JOB_MERCENARY && targetJob<=JOB_MAGICIAN;
    if(isPro)return level>=MAX_JOB_LEVEL+MAX_EXP_LEVEL &&
                    targetJob>=JOB_KNIGHT && targetJob<=JOB_ELEMENTOR;
    return false;
}
}
#endif
