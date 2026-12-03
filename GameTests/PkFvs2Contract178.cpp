#include "../Source/Program/_PendingPk/Database/PkFvs2Contract178.h"
#include <assert.h>
int main() {
    PkFvs2Contract178::Job job;
    job.eventId[0]=1;job.payloadSha256[0]=2;job.snapshotSha256[0]=3;
    job.playerId=4;job.expectedRevision=7;
    job.stageSql="EXEC dbo.PK_FVS2_DROP_STAGE_V1 1";
    job.u1Sql="CHARACTER_STR 'U1',1";
    job.advanceSql="EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 4,7,0,0";
    job.socketSql.push_back("DELETE FROM dbo.ITEM_SOCKET_V2_TBL WHERE owner_player_id=4");
    assert(PkFvs2Contract178::Valid(job));
    job.claimId[0]=5;
    assert(!PkFvs2Contract178::Valid(job));
    job.kind=PkFvs2Contract178::CLAIM;
    job.stageSql="EXEC dbo.PK_FVS2_CLAIM_STAGE_V1 1";
    assert(PkFvs2Contract178::Valid(job));
    job.socketSql[0]="DELETE FROM dbo.ITEM_SOCKET_V1_TBL";
    assert(!PkFvs2Contract178::Valid(job));
    return 0;
}
