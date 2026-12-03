#include <assert.h>
#include <windows.h>
#include "../_PendingPk/World/PkItemReservation161.h"

int main() {
    PkItemReservation161::Book pending;
    PkItemReservation161::Entry row;
    row.owner=4;row.slot=5;row.itemId=100;row.serial=200;
    row.expectedRevision=7;row.eventId[0]=1;
    row.itemPayload.push_back(9);row.projectedOwnerSnapshot.push_back(8);
    assert(pending.Reserve(row));
    assert(!pending.RebasePending(9,9));
    // A gained-EXP save and a death-loss save retire before the item drop.
    assert(pending.RebasePending(4,9));
    assert(pending.FindOwnerCopy(4,row) && row.expectedRevision==9);
    assert(pending.Dispatch(row.eventId,4,5,200));
    assert(!pending.RebasePending(4,10));
    assert(pending.Commit(row.eventId,4,5,200,10));
    assert(pending.MarkApplied(row.eventId,4,10));
}
