#ifndef FV5_UPGRADE_ATTEMPT_V1_H
#define FV5_UPGRADE_ATTEMPT_V1_H
#include <stdint.h>
namespace UpgradeAttemptV1 {
enum Outcome { RESULT_REJECTED=0, RESULT_SUCCESS=1, RESULT_FAILURE=2 };
// Nonzero, per-client-process monotonically advancing request identities.
// A closed/reopened applet cannot accept a late receipt from an old window.
inline uint32_t NextRequest() {
    static uint32_t next=0;
    if(++next==0) ++next;
    return next;
}
inline bool IsNew(uint32_t request,uint32_t last) {
    return request!=0 && (last==0 || (request!=last && uint32_t(request-last)<0x80000000u));
}
struct State {
    uint32_t pending;
    bool requireProtection;
    State():pending(0),requireProtection(false){}
    bool Pending() const {return pending!=0;}
    bool CanBegin(bool hasProtection,bool needsProtection=true) const {
        return !Pending() && (!needsProtection || !requireProtection || hasProtection);
    }
    uint32_t Begin(bool hasProtection,bool needsProtection=true) {
        if(!CanBegin(hasProtection,needsProtection))return 0;
        pending=NextRequest();return pending;
    }
    bool Finish(uint32_t request,unsigned int outcome) {
        if(!pending||pending!=request||outcome>RESULT_FAILURE)return false;
        pending=0;return true;
    }
    void SelectProtection(){requireProtection=true;}
    void AllowUnprotected(){requireProtection=false;}
};
}
#endif
