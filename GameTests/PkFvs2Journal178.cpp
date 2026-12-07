#include "../Source/Program/_Database/UnifiedSaveJournal176.h"
#include <assert.h>
int main() {
    UnifiedJournal176::Record record,decoded;
    record.kind=UnifiedJournal176::PK_DROP;
    record.player=4;record.server=1;record.revision=7;
    record.saveId[0]=1;record.eventId[0]=2;
    record.statements.push_back("EXEC dbo.PK_FVS2_DROP_STAGE_V1 1");
    record.statements.push_back("CHARACTER_STR 'U1',4");
    record.statements.push_back("DELETE FROM dbo.ITEM_SOCKET_V2_TBL WHERE owner_player_id=4");
    record.statements.push_back("EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 4,7,0,0");
    std::vector<uint8_t> bytes;
    assert(UnifiedJournal176::Encode(record,bytes));
    assert(UnifiedJournal176::Decode(bytes,decoded));
    assert(decoded.kind==UnifiedJournal176::PK_DROP && decoded.eventId[0]==2);
    // One durable death record must carry both the item projection and the
    // exact EXP loss so replay cannot commit only one half of the death.
    record.expBefore=100;record.expAfter=90;record.session=11;
    record.expEvent=12;record.amount=5;record.world=1;record.layer=0;
    record.levelBefore=record.levelAfter=1;record.loss=10;
    record.x=2;record.y=3;record.z=4;
    record.statements.back()="EXEC dbo.EXP_BOX_APPLY_V2 4,12,1,7,100,90,5,1,0,2,3,4";
    assert(UnifiedJournal176::Encode(record,bytes));
    assert(UnifiedJournal176::Decode(bytes,decoded));
    assert(decoded.expBefore==100 && decoded.expAfter==90 && decoded.expEvent==12);
    record.amount=4;
    assert(!UnifiedJournal176::Encode(record,bytes));
    record.amount=5;
    record.session=0;
    assert(!UnifiedJournal176::Encode(record,bytes));
    record.session=11;
    assert(UnifiedJournal176::Encode(record,bytes));
    assert(UnifiedJournal176::Decode(bytes,decoded));
    decoded.expEvent=0;decoded.amount=0;decoded.session=0;
    decoded.levelBefore=decoded.levelAfter=0;decoded.loss=0;
    decoded.expAfter=decoded.expBefore;
    decoded.world=0;decoded.layer=0;decoded.x=decoded.y=decoded.z=0;
    decoded.statements.back()="EXEC dbo.EXP_BOX_SAVE_ADVANCE_V1 4,7,100,100";
    decoded.kind=UnifiedJournal176::PK_CLAIM;decoded.claimId[0]=3;
    assert(UnifiedJournal176::Encode(decoded,bytes));
    assert(UnifiedJournal176::Decode(bytes,record));
    assert(record.kind==UnifiedJournal176::PK_CLAIM && record.claimId[0]==3);
    bytes[bytes.size()-5]^=1;
    assert(!UnifiedJournal176::Decode(bytes,record));
    return 0;
}
