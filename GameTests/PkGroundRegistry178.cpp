#include "../Source/Program/_PendingPk/World/PkGroundRegistry178.h"
#include <assert.h>
int main() {
    unsigned char eventId[16]={1}, claimId[16]={2}, otherClaim[16]={3};
    PkGroundRegistry178::Book book;
    PkGroundRegistry178::Entry entry;
    assert(!book.ReservePublication(0,4));
    assert(book.ReservePublication(eventId,4,false));
    assert(!book.ReservePublication(eventId,4,false));
    assert(!book.BeginClaim(eventId,9,5,claimId));
    assert(book.Published(eventId,9));
    assert(!book.Published(eventId,10));
    assert(!book.BeginClaim(eventId,10,5,claimId));
    assert(book.BeginClaim(eventId,9,5,claimId));
    assert(!book.BeginClaim(eventId,9,6,otherClaim));
    assert(book.RetryClaim(eventId,claimId,5));
    assert(!book.RetryClaim(eventId,otherClaim,5));
    assert(!book.ClaimRetired(eventId,9,5,claimId,true,false));
    assert(!book.ClaimRetired(eventId,10,5,claimId,true,true));
    assert(!book.ClaimRetired(eventId,9,6,claimId,true,true));
    assert(book.ClaimRetired(eventId,9,5,claimId,true,true));
    assert(!book.ClaimRetired(eventId,9,5,claimId,true,true));
    assert(book.Find(eventId,entry) && entry.phase==PkGroundRegistry178::CLAIMED);
    assert(!book.Retire(eventId,10));
    assert(book.Retire(eventId,9));
    assert(!book.Find(eventId,entry));
    return 0;
}
