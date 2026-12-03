#define __FV5_SAVE_PAIR179 1
#include <windows.h>
#include "../Source/Program/_Database/SavePair179Fvs2.h"
#include <assert.h>

int main() {
    PLAYER_SAVE_JOB job;
    job.playerId=4; job.serverId=1; job.expectedRevision=7;
    job.hasSaveFence=TRUE; job.hasExpBoxTag=TRUE;
    job.fvs2Kind=UnifiedJournal176::PK_DROP;
    job.expBefore=100; job.expAfter=90; job.sessionId=11;
    job.saveId[0]=1; job.pkEventId[0]=2;
    job.expBoxTag=ExpBox125::Make(ExpBox125::DEATH_LOSS,4,8,7,
        1,0,2,3,4,3,100,90);
    job.statements.push_back("EXEC dbo.PK_FVS2_DROP_STAGE_V1 ...");
    job.statements.push_back("CHARACTER_STR 'U1' ...");
    job.statements.push_back("DELETE FROM dbo.ITEM_SOCKET_V2_TBL ...");
    job.statements.push_back("EXEC dbo.EXP_BOX_APPLY_V2 ...");
    std::vector<uint8_t> bytes;UnifiedJournal176::Record replay;
    assert(SavePair179::EncodeJob(job,bytes));
    assert(UnifiedJournal176::Decode(bytes,replay));
    assert(replay.kind==UnifiedJournal176::PK_DROP && replay.expEvent==8 &&
        replay.expBefore==100 && replay.expAfter==90 && replay.amount==3 &&
        replay.session==11 && replay.eventId[0]==2);
    job.expBoxTag.amount=4;
    assert(!SavePair179::EncodeJob(job,bytes));
    job.expBoxTag.amount=3;
    job.expBoxTag.revision=8;
    assert(!SavePair179::EncodeJob(job,bytes));
    job.expBoxTag.revision=7;
    job.pkClaimId[0]=3;
    assert(!SavePair179::EncodeJob(job,bytes));
    return 0;
}
