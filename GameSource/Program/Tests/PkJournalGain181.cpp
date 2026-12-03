#include <assert.h>
#include "../_Database/UnifiedSaveJournal176.h"

int main() {
    UnifiedJournal176::Record row;
    row.kind=UnifiedJournal176::PK_DROP;
    row.player=4;row.server=1;row.revision=2;row.session=9;
    row.expBefore=578;row.expAfter=638;
    row.saveId[0]=1;row.eventId[0]=2;
    row.statements.push_back("SELECT 1");
    assert(UnifiedJournal176::Valid(row));
    std::vector<uint8_t> bytes;
    assert(UnifiedJournal176::Encode(row,bytes));
    UnifiedJournal176::Record replay;
    assert(UnifiedJournal176::Decode(bytes,replay));
    assert(replay.expBefore==578 && replay.expAfter==638);
    row.expBefore=639;
    assert(!UnifiedJournal176::Valid(row));
    row.kind=UnifiedJournal176::PK_CLAIM;
    row.claimId[0]=3;
    row.expBefore=578;row.expAfter=638;
    assert(!UnifiedJournal176::Valid(row));
    // Net baseline-to-revival EXP can still be positive after a real death.
    // Persist the gain, then the loss/box event, then the PK inventory drop.
    UnifiedJournal176::Record gain;
    gain.kind=UnifiedJournal176::EXP_ORDINARY;
    gain.player=4;gain.server=1;gain.revision=2;gain.session=9;
    gain.expBefore=578;gain.expAfter=678;gain.saveId[0]=4;
    gain.statements.push_back("SELECT 1");
    assert(UnifiedJournal176::Valid(gain));
    UnifiedJournal176::Record death;
    death.kind=UnifiedJournal176::EXP_DEATH;
    death.player=4;death.server=1;death.revision=3;death.session=9;
    death.expBefore=678;death.expAfter=668;death.expEvent=4;
    death.amount=3;death.world=1;death.saveId[0]=5;
    death.statements.push_back("SELECT 1");
    assert(UnifiedJournal176::Valid(death));
    UnifiedJournal176::Record drop;
    drop.kind=UnifiedJournal176::PK_DROP;
    drop.player=4;drop.server=1;drop.revision=4;drop.session=9;
    drop.expBefore=668;drop.expAfter=668;
    drop.saveId[0]=6;drop.eventId[0]=7;
    drop.statements.push_back("SELECT 1");
    assert(UnifiedJournal176::Valid(drop));
}
