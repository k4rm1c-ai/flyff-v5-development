#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define __FV5_FINAL_FVS2 1
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <deque>
#include <vector>
#include <string>
#include "SaveDeliveryV1.h"
#include "SavePair179Fvs2File.h"
#include "SaveRetryOwnership187.h"

using namespace SaveDeliveryV1;
using Registry=Book<PLAYER_SAVE_JOB>;
using Record=Entry<PLAYER_SAVE_JOB>;
static unsigned checks=0;
#define CHECK(x) do { ++checks; if(!(x)){std::printf("FAIL line %d: %s\n",__LINE__,#x);return 1;} }while(0)

static Request Make(Binding binding,uint64_t revision,unsigned token,bool logout=false) {
    Request r={};
    r.identity.binding=binding;
    r.identity.revision=revision;r.identity.after=100;
    r.identity.id[0]=(unsigned char)(token&255);
    r.identity.id[1]=(unsigned char)((token>>8)&255);
    r.digest[0]=42;r.logout=logout;
    return r;
}
static std::unique_ptr<PLAYER_SAVE_JOB> Job(const Request& request) {
    auto j=std::make_unique<PLAYER_SAVE_JOB>();
    const auto& i=request.identity;
    j->playerId=i.binding.owner;j->serverId=1;j->hasSaveFence=TRUE;
    j->expectedRevision=i.revision;j->expBefore=j->expAfter=i.after;j->sessionId=i.binding.session;
    j->routeServer=i.binding.route.server;j->routeCache=i.binding.route.cache;j->routeUser=i.binding.route.user;
    memcpy(j->saveId,i.id.data(),16);
    j->statements={"SELECT 1","SELECT 2","SELECT 3"}; // only serialized; never executed
    return j;
}
static Result Done(const Request& r,unsigned outcome=1) {
    return {outcome,(int64_t)(r.identity.revision+1),(int64_t)r.identity.after,0,0};
}

// Real Windows journal files and semaphore; the SQL worker's terminal outcome
// is simulated. Run only in the runner-created disposable working directory.
struct Queue {
    HANDLE slots=CreateSemaphore(NULL,2,2,NULL);
    std::deque<std::unique_ptr<PLAYER_SAVE_JOB>> jobs;
    unsigned attempts=0,receipts=0;
    bool blocked=false;
    ~Queue(){CloseHandle(slots);}
    bool Publish(PLAYER_SAVE_JOB*& job,bool notify) {
        ++attempts;
        if(blocked || WaitForSingleObject(slots,0)!=WAIT_OBJECT_0)return false;
        if(!SavePair179File::Persist(*job)){ReleaseSemaphore(slots,1,NULL);return false;}
        const auto publication=SaveRetry187::Classify(*job,slots);
        return SaveRetry187::FinishPublication(job,publication,
            [&](const PLAYER_SAVE_JOB&){if(notify)++receipts;},
            [&](PLAYER_SAVE_JOB* accepted){jobs.emplace_back(accepted);return TRUE;})!=FALSE;
    }
    bool Retire(){
        if(jobs.empty()||!SavePair179File::Acknowledge(*jobs.front()))return false;
        jobs.pop_front();return ReleaseSemaphore(slots,1,NULL)!=FALSE;
    }
};
int main(int argc,char** argv) {
    // Refuse accidental invocation in a live server directory.
    CHECK(argc==2&&!strcmp(argv[1],"--isolated-fixture"));
    char cwd[MAX_PATH]={0};
    CHECK(GetCurrentDirectoryA(MAX_PATH,cwd)>0);
    CHECK(strstr(cwd,"fv5-save-recovery-")!=nullptr);
    CHECK(GetFileAttributesA("PendingSavesV2")==INVALID_FILE_ATTRIBUTES);
    CHECK(GetFileAttributesA("PendingSaves")==INVALID_FILE_ATTRIBUTES);

    Registry b;Queue queue;Record* e=nullptr;
    CHECK(queue.slots);
    auto publish=[&](PLAYER_SAVE_JOB*& j,bool notify){return queue.Publish(j,notify);};
    Binding first={4,123,{1,2,3}};
    CHECK(!b.Register(first,5,"qa"));
    CHECK(b.Connect(1));
    CHECK(b.Register(first,5,"qa"));
    auto r=Make(first,5,1,true);
    CHECK(b.Prepare(r,Job(r),e));
    auto* original=e->job.get();
    queue.blocked=true;
    CHECK(!b.PublishPrepared(*e,publish));
    CHECK(e->phase==Prepared&&e->job.get()==original);
    CHECK(b.RetryPreparedJobs(publish)==1&&b.Outstanding()==1);
    CHECK(queue.receipts==0&&queue.jobs.empty());
    b.Disconnect(1);CHECK(b.Size()==1&&b.Outstanding()==1);
    CHECK(b.Connect(1)); // reused network ID is NOT a restored session
    CHECK(!b.Register({4,999,{1,2,3}},5,"qa"));
    CHECK(b.Probe(r,e)==Denied);
    queue.blocked=false;
    CHECK(b.RetryPreparedJobs(publish)==0&&queue.jobs.size()==1&&queue.receipts==0);
    CHECK(queue.jobs.front().get()==original);
    CHECK(b.RetryPreparedJobs(publish)==0&&queue.jobs.size()==1);
    std::vector<PLAYER_SAVE_JOB*> recovered;
    CHECK(SavePair179File::Recover(recovered,1)&&recovered.size()==1);
    std::vector<uint8_t> before,after;
    CHECK(SavePair179::EncodeJob(*original,before)&&SavePair179::EncodeJob(*recovered.front(),after));
    CHECK(before==after);
    CHECK(recovered.front()->routeServer==0&&recovered.front()->sessionId==123);
    delete recovered.front();recovered.clear();
    bool notify=true;
    CHECK(!b.Complete(r.identity,{1,9,100,0,0},&notify)&&!notify);
    CHECK(queue.Retire());
    CHECK(b.Complete(r.identity,Done(r),&notify)&&!notify);
    CHECK(b.Size()==0&&b.Outstanding()==0);
    CHECK(!b.Complete(r.identity,Done(r),&notify)&&!notify);
    CHECK(b.Register({4,999,{1,2,3}},6,"qa"));

    // A connected exact delivery still receives normal acceptance and completion.
    Binding next={4,999,{1,2,3}};
    auto nextRequest=Make(next,6,2,true);
    CHECK(b.Prepare(nextRequest,Job(nextRequest),e));
    CHECK(b.PublishPrepared(*e,publish)&&queue.receipts==1);
    CHECK(!b.PublishPrepared(*e,publish));
    CHECK(queue.jobs.size()==1&&queue.Retire());
    CHECK(b.Complete(nextRequest.identity,Done(nextRequest),&notify)&&notify);
    CHECK(b.ReleaseLogout(nextRequest.identity)&&b.Size()==0);

    // Graceful shutdown drains prepared work under backpressure. No new join,
    // no receipt to a closing endpoint, and no dropped or duplicate job.
    Registry closing;CHECK(closing.Connect(10));
    std::vector<Request> pending;
    for(unsigned id=1;id<=MaxOutstanding;++id) {
        Binding binding={id,1000+id,{10,20,100+id}};
        auto account="shutdown"+std::to_string(id);
        CHECK(closing.Register(binding,0,account.c_str()));
        pending.push_back(Make(binding,0,100+id,true));
        CHECK(closing.Prepare(pending.back(),Job(pending.back()),e));
    }
    CHECK(closing.Outstanding()==MaxOutstanding);
    CHECK(closing.RetryPreparedJobs(publish)==MaxOutstanding-2);
    CHECK(queue.jobs.size()==2&&queue.receipts==3);
    closing.StopAccepting();
    CHECK(!closing.Connect(10)&&!closing.Connect(11));
    CHECK(!closing.Register({200,1,{10,20,200}},0,"new"));
    CHECK(closing.Probe(pending[2],e)==Denied);
    CHECK(closing.RetryPreparedJobs(publish)==MaxOutstanding-2);
    unsigned completed=0;
    while(completed<MaxOutstanding){
        CHECK(!queue.jobs.empty());
        const DWORD id=queue.jobs.front()->playerId;
        CHECK(id==completed+1);
        CHECK(queue.Retire());
        notify=true;
        CHECK(closing.Complete(pending[id-1].identity,Done(pending[id-1]),&notify)&&!notify);
        ++completed;
        const size_t waiting=closing.RetryPreparedJobs(publish);
        CHECK(waiting+queue.jobs.size()==MaxOutstanding-completed);
        CHECK(queue.receipts==3);
        CHECK(closing.Outstanding()==MaxOutstanding-completed);
    }
    CHECK(closing.Size()==0&&closing.Outstanding()==0&&queue.jobs.empty());
    CHECK(SavePair179File::Recover(recovered,1)&&recovered.empty());

    // Stale terminal result never becomes a successful release or rejoin.
    Registry stale;CHECK(stale.Connect(1)&&stale.Register(first,5,"qa"));
    CHECK(stale.Prepare(r,Job(r),e));
    stale.Disconnect(1);CHECK(stale.Connect(1));
    CHECK(stale.RetryPreparedJobs(publish)==0&&queue.jobs.size()==1);
    CHECK(queue.Retire());
    CHECK(stale.Complete(r.identity,{3,9,90,0,0},&notify)&&!notify);
    CHECK(!stale.ReleaseLogout(r.identity)&&stale.Size()==1);
    CHECK(!stale.Register(next,9,"qa"));
    Registry cold;CHECK(cold.Connect(1));CHECK(cold.Probe(r,e)==Denied);
    // A new authenticated join can be admitted only after issuing the exact
    // one-use authorization ticket to the AccountServer. No password is retained.
    Registry auth;Binding joining={42,123456,{7,8,9}};
    CHECK(!auth.BeginJoin(joining,111,0,"Alpha-Test",100));
    CHECK(auth.Connect(7));
    CHECK(!auth.ConsumeJoin(joining,111,0,"Alpha-Test",100));
    CHECK(!auth.BeginJoin(joining,0,0,"Alpha-Test",100));
    CHECK(!auth.BeginJoin(joining,111,3,"Alpha-Test",100));
    CHECK(auth.BeginJoin(joining,111,0,"Alpha-Test",100));
    CHECK(auth.PendingJoins()==1);
    CHECK(!auth.BeginJoin(joining,111,0,"Alpha-Test",101));
    CHECK(!auth.BeginJoin({43,123457,{7,8,10}},112,1,"alpha-test",101));
    CHECK(!auth.BeginJoin({43,123457,{7,8,9}},112,1,"other",101));
    CHECK(!auth.ConsumeJoin(joining,112,0,"Alpha-Test",101));
    CHECK(!auth.ConsumeJoin(joining,111,1,"Alpha-Test",101));
    CHECK(!auth.ConsumeJoin(joining,111,0,"another",101));
    CHECK(!auth.ConsumeJoin({42,999,{7,8,9}},111,0,"Alpha-Test",101));
    CHECK(!auth.ConsumeJoin({42,123456,{7,8,10}},111,0,"Alpha-Test",101));
    CHECK(auth.PendingJoins()==1);
    CHECK(auth.ConsumeJoin(joining,111,0,"alpha-test",101));
    CHECK(!auth.ConsumeJoin(joining,111,0,"alpha-test",101));
    CHECK(auth.PendingJoins()==0);
    CHECK(auth.Register(joining,5,"alpha-test"));
    CHECK(!auth.BeginJoin({42,222,{7,8,9}},111,0,"alpha-test",102));
    auth.Disconnect(7);
    CHECK(auth.Connect(7));
    CHECK(!auth.ConsumeJoin(joining,111,0,"alpha-test",103));
    Binding replacement={42,222,{7,8,9}};
    CHECK(auth.BeginJoin(replacement,112,0,"alpha-test",103));
    CHECK(!auth.ConsumeJoin(joining,111,0,"alpha-test",104));
    auth.Disconnect(7);
    CHECK(auth.PendingJoins()==0&&auth.Connect(7));
    CHECK(!auth.ConsumeJoin(replacement,112,0,"alpha-test",105));
    CHECK(auth.BeginJoin(replacement,112,0,"alpha-test",105));
    CHECK(!auth.CancelJoin(joining)&&auth.CancelJoin(replacement));
    CHECK(auth.PendingJoins()==0);
    // Expiry and wraparound, with identical route reused safely.
    CHECK(auth.BeginJoin(replacement,112,0,"alpha-test",1000));
    CHECK(!auth.ConsumeJoin(replacement,112,0,"alpha-test",61000));
    CHECK(auth.PendingJoins()==0);
    CHECK(auth.BeginJoin(replacement,112,0,"alpha-test",0xfffffff0u));
    CHECK(auth.ConsumeJoin(replacement,112,0,"alpha-test",0x00000010u));
    CHECK(!auth.BeginJoin(replacement,112,0,"012345678901234567890123456789012",100));
    CHECK(auth.BeginJoin(replacement,112,0,"alpha-test",200));
    auth.StopAccepting();CHECK(auth.PendingJoins()==0);
    CHECK(!auth.Connect(7)&&!auth.ConsumeJoin(replacement,112,0,"alpha-test",201));
    for(uint32_t elapsed=0;elapsed<120000;++elapsed)
        CHECK(SaveDeliveryV1::FreshJoinTicket(0xfffffff0u,0xfffffff0u+elapsed)==(elapsed<60000));
    // The shared registry must admit and retire both owner identities as a unit.
    Registry pairs;
    const Binding pa={100,5000,{10,20,30}},pb={101,5001,{10,20,31}};
    CHECK(pairs.Connect(10)&&pairs.Register(pa,0,"pair-a")&&pairs.Register(pb,0,"pair-b"));
    Request ra=Make(pa,0,51),rb=Make(pb,0,52);
    ra.pairId[0]=rb.pairId[0]=99;
    CHECK(pairs.Outstanding()==0);
    CHECK(!pairs.Prepare(ra,Job(ra),e));
    auto invalid=rb;invalid.pairId[0]=98;
    CHECK(!pairs.AdmitPair(ra,invalid)&&pairs.Outstanding()==0);
    invalid=rb;invalid.logout=true;
    CHECK(!pairs.AdmitPair(ra,invalid)&&pairs.Outstanding()==0);
    invalid=rb;invalid.identity.id=ra.identity.id;
    CHECK(!pairs.AdmitPair(ra,invalid));
    invalid=rb;invalid.identity.id=ra.pairId;
    CHECK(!pairs.AdmitPair(ra,invalid));
    CHECK(!pairs.AdmitPair(ra,ra));
    CHECK(pairs.AdmitPair(ra,rb)&&pairs.Outstanding()==2);
    CHECK(!pairs.AdmitPair(ra,rb));
    auto split=ra;split.pairId={};
    CHECK(pairs.Probe(split,e)==Denied&&!e);
    CHECK(pairs.Probe(ra,e)==RetryAdmitted);
    CHECK(pairs.Probe(rb,e)==RetryAdmitted);
    CHECK(!pairs.Complete(ra.identity,Done(ra)));
    bool pairedNotify=true;
    auto wrong=Done(rb);wrong.revision+=1;
    CHECK(!pairs.CompletePair(ra,rb,Done(ra),wrong,&pairedNotify)&&!pairedNotify);
    CHECK(pairs.Outstanding()==2);
    CHECK(pairs.Probe(ra,e)==RetryAdmitted&&pairs.Probe(rb,e)==RetryAdmitted);
    CHECK(pairs.CompletePair(ra,rb,Done(ra),Done(rb),&pairedNotify)&&pairedNotify);
    CHECK(pairs.Outstanding()==0);
    CHECK(pairs.Probe(ra,e)==RetryTerminal&&pairs.Probe(rb,e)==RetryTerminal);
    CHECK(!pairs.CompletePair(ra,rb,Done(ra),Done(rb)));
    CHECK(pairs.Probe(split,e)==Denied);
    auto nextPairA=Make(pa,1,53),nextPairB=Make(pb,1,54);
    nextPairA.pairId[0]=nextPairB.pairId[0]=100;
    CHECK(pairs.AdmitPair(nextPairA,nextPairB));
    pairs.Disconnect(10);CHECK(pairs.Connect(10));
    CHECK(pairs.Probe(nextPairA,e)==Denied);
    CHECK(pairs.CompletePair(nextPairA,nextPairB,Done(nextPairA),Done(nextPairB),&pairedNotify)&&!pairedNotify);
    CHECK(pairs.Size()==0&&pairs.Outstanding()==0);
    // Recovery is a fresh authenticated login, not a rebinding of an old
    // session. The stale SQL outcome must have finished, and its World
    // connection must have disconnected before any recovery ticket exists.
    Registry reconnect;
    Binding oldBinding={201,811,{51,52,53}},newBinding={201,812,{61,62,63}};
    CHECK(reconnect.Connect(51)&&reconnect.Connect(61));
    CHECK(reconnect.Register(oldBinding,7,"Recovery-Test"));
    auto oldRequest=Make(oldBinding,7,121);
    CHECK(reconnect.Prepare(oldRequest,Job(oldRequest),e));
    CHECK(!reconnect.BeginJoin(newBinding,92,0,"recovery-test",100));
    CHECK(!reconnect.RegisterAuthoritative(newBinding,8,100,"recovery-test"));
    CHECK(reconnect.PublishPrepared(*e,publish)&&queue.Retire());
    CHECK(!reconnect.BeginJoin(newBinding,92,0,"recovery-test",101));
    CHECK(reconnect.Complete(oldRequest.identity,{3,9,90,0,0},&notify)&&notify);
    CHECK(!reconnect.BeginJoin(newBinding,92,0,"recovery-test",102));
    reconnect.Disconnect(51);
    CHECK(reconnect.Size()==1&&reconnect.Outstanding()==0);
    CHECK(reconnect.Connect(51));
    CHECK(!reconnect.BeginJoin({201,811,{61,62,63}},92,0,"recovery-test",103));
    CHECK(!reconnect.BeginJoin(newBinding,92,0,"wrong-account",103));
    CHECK(!reconnect.BeginJoin({202,813,{61,62,63}},92,0,"recovery-test",103));
    CHECK(reconnect.BeginJoin(newBinding,92,0,"recovery-test",103));
    CHECK(!reconnect.ConsumeJoin(newBinding,93,0,"recovery-test",104));
    CHECK(reconnect.ConsumeJoin(newBinding,92,0,"recovery-test",104));
    CHECK(!reconnect.ConsumeJoin(newBinding,92,0,"recovery-test",104));
    CHECK(!reconnect.CanRegisterAuthoritative(newBinding,8,90,"recovery-test"));
    CHECK(!reconnect.CanRegisterAuthoritative(newBinding,9,100,"recovery-test"));
    CHECK(!reconnect.RegisterAuthoritative(newBinding,8,90,"recovery-test"));
    CHECK(reconnect.Size()==1&&reconnect.Probe(oldRequest,e)==Denied);
    CHECK(reconnect.RegisterAuthoritative(newBinding,9,90,"recovery-test"));
    CHECK(reconnect.Size()==1&&reconnect.Outstanding()==0);
    CHECK(reconnect.Probe(oldRequest,e)==Denied);
    CHECK(reconnect.Probe(Make(newBinding,8,122),e)==Denied);
    CHECK(reconnect.Probe(Make(newBinding,9,122),e)==Fresh);
    // Never clear tagged/paired/unresolved or non-authoritative stale state.
    for(int kind=0;kind<3;++kind){
        Registry held;CHECK(held.Connect(51)&&held.Connect(61));
        CHECK(held.Register(oldBinding,7,"recovery-test"));
        auto request=oldRequest;request.tagged=kind==0;
        CHECK(held.Prepare(request,Job(request),e));
        CHECK(held.PublishPrepared(*e,publish)&&queue.Retire());
        if(kind!=2)CHECK(held.Complete(request.identity,kind==1?Result{3,-1,-1,0,0}:Result{3,9,90,0,0}));
        held.Disconnect(51);
        CHECK(!held.BeginJoin(newBinding,92,0,"recovery-test",105));
        CHECK(!held.RegisterAuthoritative(newBinding,9,90,"recovery-test"));
        CHECK(held.Size()==1);
    }
    Registry pk;
    Binding p={301,9001,{101,102,103}};
    CHECK(!pk.HasLivePkRoute(p.owner,p.route)&&!pk.CanUsePkRoute(p,10));
    CHECK(pk.Connect(101)&&pk.Register(p,10,"pk-route"));
    CHECK(pk.HasLivePkRoute(p.owner,p.route)&&pk.CanUsePkRoute(p,10));
    CHECK(!pk.CanUsePkRoute(p,9)&&!pk.CanUsePkRoute(p,INT64_MAX));
    CHECK(!pk.CanUsePkRoute({301,9002,{101,102,103}},10));
    CHECK(!pk.HasLivePkRoute(302,p.route)&&!pk.HasLivePkRoute(301,{101,102,104}));
    CHECK(!pk.HasLivePkRoute(301,{101,Unknown,Unknown}));
    CHECK(pk.CanUsePkRoute({301,9001,{101,Unknown,Unknown}},10));
    CHECK(!pk.CanUsePkRoute({301,9002,{101,Unknown,Unknown}},10));
    CHECK(!pk.CanUsePkRoute({301,9001,{101,Unknown,103}},10));
    CHECK(!pk.CanUsePkRoute({301,9001,{102,Unknown,Unknown}},10));
    auto death=Make(p,10,201);death.tagged=true;
    CHECK(pk.Prepare(death,Job(death),e)&&!pk.CanUsePkRoute(p,10));
    CHECK(pk.PublishPrepared(*e,publish)&&queue.Retire()&&!pk.HasLivePkRoute(p.owner,p.route));
    CHECK(pk.Complete(death.identity,Done(death))&&pk.CanUsePkRoute(p,11)&&!pk.CanUsePkRoute(p,10));
    CHECK(pk.CanUsePkRoute(p,12)); // SQL ledger enforces exact authoritative revision
    auto last=Make(p,12,202,true);
    CHECK(pk.Prepare(last,Job(last),e)&&pk.PublishPrepared(*e,publish)&&queue.Retire());
    CHECK(pk.Complete(last.identity,Done(last))&&!pk.HasLivePkRoute(p.owner,p.route));
    pk.Disconnect(101);CHECK(pk.Connect(101)&&!pk.CanUsePkRoute(p,13));
    CHECK(RemoveDirectoryA("PendingSavesV2"));
    std::printf("PASS %u checks; actual FVS2 file round trips; simulated SQL completion only\n",checks);
    return 0;
}
