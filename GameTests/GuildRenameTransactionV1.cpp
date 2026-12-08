#include "../Source/Program/_Common/GuildRenameTransactionV1.h"
#include <cassert>
#include <cstdio>
using namespace GuildRenameTransactionV1;
int main(){
    assert(ItemRouteEnabled); // Matched beta candidate activation contract.
    Request q={};q.operation[0]=1;q.owner=123;q.guild=1;q.server=1;q.slot=17;
    q.item=ScrollItem;q.serial=777;q.count=2;q.expectedRevision=7;q.route={3,4,5};
    memcpy(q.previous,"OldName",8);memcpy(q.desired,"NewName",8);
    Inventory before={17,ScrollItem,777,2,true,true,false},after=before;--after.count;
    assert(Valid(q)&&ExactBefore(q,before)&&ExactAfter(q,after));
    assert(NewName("Ab3")&&NewName("Abcdefghijklmnop"));
    assert(!NewName("Ab")&&!NewName("Abcdefghijklmnopq")&&NewName("1Bad"));
    assert(NewName("Bad Name")&&NewName("7th Heaven")&&!NewName("Bad-Name")&&!NewName("Bad'Name")&&!NewName("Bad  Name")&&!NewName(" Bad")&&!NewName("Bad "));
    assert(SameName("NewName","newname")&&!SameName("NewName","NewName2"));
    for(unsigned mask=0;mask<32;++mask)
        assert(CanPrepare(q,before,q.route,mask&1,mask&2,mask&4,mask&8,mask&16)==(mask==15));
    auto wrong=q;wrong.route.attachment++;assert(!Same(q,wrong));
    wrong=q;wrong.serial++;assert(!Same(q,wrong));
    wrong=q;memcpy(wrong.desired,"oldname",8);assert(!Valid(wrong));
    auto committed=Receipt{q,Committed,8},rejected=Receipt{q,Rejected,7};
    Reservation a;assert(a.Prepare(q,before,q.route,true,true,true,true,false));
    assert(a.Submit()&&a.BlocksOwnerSave()&&!a.CancelUnsent());
    assert(!a.Accept(committed,false)&&a.Accept(committed,true)&&!a.Accept(committed,true));
    assert(a.CanApply(before,q.route,true)&&a.CompleteApplied(after,q.route,true));
    assert(!a.BlocksOwnerSave()&&!a.CompleteApplied(after,q.route,true));
    Reservation b;assert(b.Prepare(q,before,q.route,true,true,true,true,false)&&b.Submit());
    assert(b.Accept(rejected,true)&&b.CompleteRejected(before,q.route,true)&&!b.BlocksOwnerSave());
    Reservation c;assert(c.Prepare(q,before,q.route,true,true,true,true,false)&&c.Submit()&&c.Accept(committed,true));
    auto replaced=before;replaced.serial++;assert(!c.CanApply(replaced,q.route,true));
    assert(c.Get()==ReloadRequired&&c.BlocksOwnerSave()&&!c.RecoverByReload(true,false));
    assert(c.RecoverByReload(true,true)&&!c.BlocksOwnerSave());
    q.count=1;before.count=1;
    Inventory empty={17,0,0,0,false,false,false};
    assert(ExactBefore(q,before)&&ExactAfter(q,empty));
    puts("PASS Guild Rename name validation, master authority, reservation and exact receipt contract");
    return 0;
}
