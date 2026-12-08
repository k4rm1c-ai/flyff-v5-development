#include "../Source/Program/_Common/GuildRejoinTransactionV1.h"
#include <cassert>
using namespace GuildRejoinTransactionV1;
int main(){
    assert(ItemRouteEnabled); // Matched beta candidate activation contract.
    Request q={};q.operation[0]=1;q.owner=123;q.server=1;q.slot=17;
    q.item=ScrollItem;q.serial=777;q.count=2;q.expectedRevision=9;q.saveNonce=22;
    q.route={3,4,5};memcpy(q.expiry,"202612101200",13);
    const char now[]="202612081200",newExpiry[]="202612111200",expired[]="202612081200";
    Inventory before={17,ScrollItem,777,2,true,true,false};
    Inventory after=before;--after.count;
    assert(Minute("202402291200")&&!Minute("202302291200")&&!Minute("202613101200"));
    assert(Minute("200001010000")&&!Minute("202612102460")&&!Minute("20261210006x"));
    assert(Valid(q)&&Active(q.expiry,now)&&!Active(expired,now));
    assert(ExactBefore(q,before)&&ExactAfter(q,after)&&!ExactAfter(q,before));
    for(unsigned mask=0;mask<32;++mask){
        const bool endpoint=mask&1,guildless=mask&2,baseline=mask&4,ready=mask&8,conflict=mask&16;
        assert(CanPrepare(q,before,q.route,endpoint,guildless,baseline,ready,conflict,q.expiry,now)==(mask==15));
    }
    assert(!CanPrepare(q,before,q.route,true,true,true,true,false,newExpiry,now));
    assert(!CanPrepare(q,before,q.route,true,true,true,true,false,q.expiry,q.expiry));
    Request other=q;other.route.attachment++;assert(!Same(q,other));
    other=q;other.serial++;assert(!Same(q,other));
    other=q;other.operation[1]=1;assert(!Same(q,other));
    other=q;other.saveNonce++;assert(!Same(q,other));
    Receipt commit={q,Committed,10},reject={q,Rejected,9};
    Reservation a;
    assert(a.Prepare(q,before,q.route,true,true,true,true,false,q.expiry,now));
    assert(a.BlocksOwnerSave()&&a.Submit()&&!a.CancelUnsent());
    assert(!a.Accept(commit,false));
    Receipt wrong=commit;wrong.request=other;assert(!a.Accept(wrong,true));
    assert(a.Accept(commit,true)&&!a.Accept(commit,true));
    assert(a.CanApply(before,q.route,true,true,q.expiry));
    assert(a.CompleteApplied(after,q.route,true,true)&&!a.BlocksOwnerSave());
    assert(!a.CompleteApplied(after,q.route,true,true));
    assert(CanPublish(q,q.route,true,true,q.expiry,true));
    assert(!CanPublish(q,q.route,true,true,newExpiry,true));
    assert(!CanPublish(q,q.route,true,false,q.expiry,true));
    assert(!CanPublish(q,q.route,true,true,q.expiry,false));
    Reservation b;assert(b.Prepare(q,before,q.route,true,true,true,true,false,q.expiry,now));
    assert(b.Submit()&&b.Accept(reject,true)&&b.CompleteRejected(before,q.route,true));
    assert(!b.BlocksOwnerSave());
    Reservation c;assert(c.Prepare(q,before,q.route,true,true,true,true,false,q.expiry,now));
    assert(c.Submit()&&c.Accept(commit,true)&&!c.CanApply(before,q.route,true,true,newExpiry));
    assert(c.Get()==ReloadRequired&&c.BlocksOwnerSave()&&!c.RecoverByReload(true,false));
    assert(c.RecoverByReload(true,true)&&!c.BlocksOwnerSave());
    q.count=1;before.count=1;
    Inventory empty={17,0,0,0,false,false,false};
    assert(ExactBefore(q,before)&&ExactAfter(q,empty));
    assert(!ExactAfter(q,after));
    Reservation d;assert(d.Prepare(q,before,q.route,true,true,true,true,false,q.expiry,now));
    assert(d.CancelUnsent()&&!d.Submit()&&!d.BlocksOwnerSave());
    return 0;
}
