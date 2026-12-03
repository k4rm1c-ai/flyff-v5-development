#include "../_PendingPk/World/PkGroundRegistry178.h"
#include <assert.h>

int main() {
    const unsigned char eventId[16]={1};
    const unsigned char claimId[16]={2};
    PkGroundRegistry178::Book book;
    assert(book.ReservePublication(eventId,42));
    PkGroundRegistry178::Entry entry;
    assert(book.Find(eventId,entry) && entry.phase==PkGroundRegistry178::PUBLISHING);
    assert(!book.BindPublishedObject(eventId,0)); // AddObj has not assigned ID.
    assert(book.CancelUnpublished(eventId)); // a failed spawn can be retried.
    assert(book.ReservePublication(eventId,42));
    assert(!book.BeginClaim(eventId,75,42,claimId));
    assert(book.BindPublishedObject(eventId,75));
    assert(book.BindPublishedObject(eventId,75)); // duplicate callback is safe.
    assert(!book.BindPublishedObject(eventId,76));
    assert(!book.BeginClaim(eventId,75,43,claimId)); // no nonowner claim.
    assert(book.BeginClaim(eventId,75,42,claimId));
    const unsigned char packet[3]={9,8,7};
    assert(book.SetClaimPacket(eventId,claimId,packet,sizeof(packet),100));
    std::vector<unsigned char> due;
    assert(!book.DueClaimPacket(42,99,due));
    assert(book.DueClaimPacket(42,100,due) && due.size()==3 && due[0]==9);
    due.clear();
    assert(!book.DueClaimPacket(42,101,due)); // same packet waits for retry timer.
    assert(book.HasClaimant(42));
    assert(book.RetryClaim(eventId,claimId,42)); // lost receipt reuses claim ID.
    assert(!book.RetryClaim(eventId,claimId,43));
    assert(!book.ClaimRetired(eventId,75,42,claimId,true,false));
    assert(book.RetryClaim(eventId,claimId,42));
    assert(book.ClaimRetired(eventId,75,42,claimId,true,true));
    assert(!book.HasClaimant(42));
    assert(book.Retire(eventId,75));
    assert(!book.Find(eventId,entry));
}
