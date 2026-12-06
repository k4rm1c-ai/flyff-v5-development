#ifndef FV5_EXP_BOX_COLLECTION_V1_H
#define FV5_EXP_BOX_COLLECTION_V1_H
#include <stdint.h>

// V21 donor CommonCtrl.h: OPEN_COOLTIME = SEC(10).
// Keep unsigned elapsed arithmetic valid across the Win32 tick rollover.
namespace ExpBoxCollectionV1 {
static const uint32_t DURATION_MS=10000u;
struct State {
    uint64_t event;
    uint32_t object, start;
    bool active, submitted;
    State():event(0),object(0),start(0),active(false),submitted(false){}
    bool Matches(uint32_t id,uint64_t ev) const {
        return active && object==id && event==ev;
    }
    bool Begin(uint32_t id,uint64_t ev,uint32_t now) {
        if(active || !id || id==0xffffffffu || !ev) return false;
        object=id; event=ev; start=now; active=true; submitted=false; return true;
    }
    uint32_t Elapsed(uint32_t now) const {
        if(!active) return 0;
        const uint32_t delta=now-start;
        return delta<DURATION_MS ? delta : DURATION_MS;
    }
    bool Ready(uint32_t now) const { return active && !submitted && Elapsed(now)==DURATION_MS; }
    void Reset() { *this=State(); }
};
}
#endif
