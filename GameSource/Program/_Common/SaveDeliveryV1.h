#ifndef FV5_SAVE_DELIVERY_V1_H
#define FV5_SAVE_DELIVERY_V1_H
#include <stdint.h>
#include <array>
#include <map>
#include <set>
#include <deque>
#include <string>
#include <memory>
#include <stddef.h>
#include <string.h>
namespace SaveDeliveryV1 {
// Process-local registry. Every session must originate in an authenticated
// SQL join. Unknown sessions fail closed after DB restart. Lock externally.
static const uint32_t Unknown=UINT32_MAX;
static const size_t MaxSessions=4096,MaxOutstanding=64,MaxReleased=4096;
struct Route {uint32_t server,cache,user;};
inline bool Equal(Route a,Route b){return a.server==b.server&&a.cache==b.cache&&a.user==b.user;}
inline bool Endpoint(uint32_t x){return x&&x!=Unknown;}
inline bool Original(Route r){return Endpoint(r.server)&&Endpoint(r.cache)&&Endpoint(r.user);}
inline bool Allowed(Route original,Route supplied){
 return Original(original)&&original.server==supplied.server&&
   (Equal(original,supplied)||(supplied.cache==Unknown&&supplied.user==Unknown));
}
struct Binding {uint32_t owner;uint64_t session;Route route;};
inline bool Valid(const Binding& b){return Endpoint(b.owner)&&b.session&&Original(b.route);}
inline bool Same(const Binding& a,const Binding& b){return a.owner==b.owner&&a.session==b.session&&Equal(a.route,b.route);}
using SaveId=std::array<unsigned char,16>;
using Digest=std::array<unsigned char,32>;
struct Identity {Binding binding;uint64_t revision,after;SaveId id;};
inline bool HasId(const SaveId& id){for(auto x:id)if(x)return true;return false;}
inline bool Valid(const Identity& i){
 return Endpoint(i.binding.owner)&&i.binding.session&&Endpoint(i.binding.route.server)&&
  i.revision<INT64_MAX&&i.after<=INT64_MAX&&HasId(i.id);
}
inline bool Same(const Identity& a,const Identity& b){return Same(a.binding,b.binding)&&a.revision==b.revision&&a.after==b.after&&a.id==b.id;}
struct Request {Identity identity;Digest digest;bool tagged,logout;SaveId pairId{};char guildRejoinExpiry[13]={};uint32_t guildRenameId=0;char guildPrevious[48]={},guildDesired[48]={};};
struct JoinTicket {Binding binding;uint32_t auth;uint32_t slot;uint32_t issued;std::string account;};
static const uint32_t JoinTicketLifetime=60000;
inline bool FreshJoinTicket(uint32_t issued,uint32_t now){return uint32_t(now-issued)<JoinTicketLifetime;}

inline bool Same(const Request& a,const Request& b){return Same(a.identity,b.identity)&&a.digest==b.digest&&a.tagged==b.tagged&&a.logout==b.logout&&a.pairId==b.pairId&&!memcmp(a.guildRejoinExpiry,b.guildRejoinExpiry,13)&&a.guildRenameId==b.guildRenameId&&!memcmp(a.guildPrevious,b.guildPrevious,48)&&!memcmp(a.guildDesired,b.guildDesired,48);}
struct Result {uint32_t outcome;int64_t revision,exp;uint64_t deadline,claimEvent;uint32_t guildRejoinOutcome=0;uint64_t guildRenamePublication=0;};
inline bool Success(const Result& r){return r.outcome==1||r.outcome==2;}
inline bool Valid(const Identity& i,const Result& r){
 return Valid(i)&&((Success(r)&&r.revision==(int64_t)(i.revision+1)&&r.exp==(int64_t)i.after&&
    (r.guildRejoinOutcome==0||((r.guildRejoinOutcome==1||r.guildRejoinOutcome==3)&&!r.deadline&&!r.claimEvent)))||
   (r.outcome==3&&r.deadline==0&&r.claimEvent==0&&r.guildRejoinOutcome==0));
}
enum Phase {Idle,Prepared,Admitted,Terminal};
enum ProbeResult {Denied,Busy,Fresh,RetryPrepared,RetryAdmitted,RetryTerminal};
template<class Job> struct Entry {
 Binding binding{};std::string account;uint64_t initialRevision=0;Phase phase=Idle;
 Request request{};Result result{};std::unique_ptr<Job> job;bool disconnected=false;
};
template<class Job> class Book {
 std::map<uint32_t,Entry<Job>> entries_;
 std::map<uint32_t,JoinTicket> pendingJoins_;
 std::set<uint32_t> connected_;
 std::deque<Identity> released_;
 size_t outstanding_=0;
 bool accepting_=true;
public:
 size_t Size()const{return entries_.size();}
 size_t Outstanding()const{return outstanding_;}
 bool CanRenameOwner(uint32_t owner)const{
  auto it=entries_.find(owner);if(!accepting_||it==entries_.end())return false;
  const auto& e=it->second;
  return !e.disconnected&&connected_.count(e.binding.route.server)!=0&&
   (e.phase==Idle||(e.phase==Terminal&&Success(e.result)&&!e.request.logout));
 }
 bool Connect(uint32_t server){return accepting_&&Endpoint(server)&&connected_.insert(server).second;}
 static std::string Account(const char* value){
  if(!value)return {};
  size_t n=0;while(n<=32 && value[n])++n;
  if(n>32)return {};
  std::string result(value,n);
  if(result.empty()||result.size()>32)return {};
  for(auto& c:result)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  return result;
 }
 bool CanRegister(const Binding& b,uint64_t revision,const char* account)const{
  const auto name=Account(account);
  if(!accepting_||name.empty()||!Valid(b)||revision>=INT64_MAX||!connected_.count(b.route.server)||
   entries_.size()>=MaxSessions||entries_.count(b.owner))return false;
  for(const auto& x:entries_)if(x.second.account==name)return false;
  return true;
 }
 // Only a fully retired, rejected ordinary snapshot on a disconnected
 // World connection may enter the fresh authentication path. Its retained
 // rejection journal is not replayed, removed, or used as state.
 bool CanRequestJoin(const Binding& b,const char* account)const{
  if(CanRegister(b,0,account))return true;
  const auto name=Account(account);
  if(!accepting_||name.empty()||!Valid(b)||!connected_.count(b.route.server))return false;
  auto it=entries_.find(b.owner);
  if(it==entries_.end())return false;
  const auto& old=it->second;
  if(old.account!=name||!old.disconnected||old.binding.session==b.session||
     old.phase!=Terminal||old.result.outcome!=3||old.request.tagged||
     HasId(old.request.pairId)||old.job||old.result.revision<0||old.result.exp<0)
     return false;
  for(const auto& entry:entries_)
   if(entry.first!=b.owner&&(entry.second.account==name||Equal(entry.second.binding.route,b.route)))
      return false;
  return true;
 }
 // The caller must hold the delivery/snapshot locks, consume a fresh
 // AccountServer ticket, verify SQL account and slot ownership, and finish
 // the native authoritative character load before registering.
 bool CanRegisterAuthoritative(const Binding& b,uint64_t revision,uint64_t exp,const char* account)const{
  if(revision>=INT64_MAX||exp>INT64_MAX)return false;
  if(CanRegister(b,revision,account))return true;
  if(!CanRequestJoin(b,account))return false;
  const auto& old=entries_.find(b.owner)->second;
  return (uint64_t)old.result.revision==revision&&(uint64_t)old.result.exp==exp;
 }
 bool RegisterAuthoritative(const Binding& b,uint64_t revision,uint64_t exp,const char* account){
  if(!CanRegisterAuthoritative(b,revision,exp,account))return false;
  Entry<Job> next;next.binding=b;next.account=Account(account);next.initialRevision=revision;
  auto old=entries_.find(b.owner);
  if(old!=entries_.end())old->second=std::move(next);
  else entries_.emplace(b.owner,std::move(next));
  return true;
 }
 // Under the existing delivery lock: bind the AccountServer round trip
 // to the exact current connection, account, slot and World nonce.
 bool BeginJoin(const Binding& b,uint32_t auth,uint32_t slot,const char* account,uint32_t now){
  const auto name=Account(account);
  if(!Endpoint(auth)||slot>=3||!CanRequestJoin(b,account))return false;
  for(auto it=pendingJoins_.begin();it!=pendingJoins_.end();)
   if(!FreshJoinTicket(it->second.issued,now))it=pendingJoins_.erase(it);else ++it;
  if(pendingJoins_.size()>=MaxSessions||pendingJoins_.count(b.owner))return false;
  for(const auto& p:pendingJoins_)
   if(p.second.account==name || Equal(p.second.binding.route,b.route))return false;
  pendingJoins_.emplace(b.owner,JoinTicket{b,auth,slot,now,name});return true;
 }
 bool ConsumeJoin(const Binding& b,uint32_t auth,uint32_t slot,const char* account,uint32_t now){
  auto it=pendingJoins_.find(b.owner);
  if(it==pendingJoins_.end())return false;
  if(!FreshJoinTicket(it->second.issued,now)){pendingJoins_.erase(it);return false;}
  const auto& ticket=it->second;
  if(!Same(ticket.binding,b)||ticket.auth!=auth||ticket.slot!=slot||ticket.account!=Account(account)||
     !CanRequestJoin(b,account))return false;
  pendingJoins_.erase(it);return true;
 }
 bool CancelJoin(const Binding& b){
  auto it=pendingJoins_.find(b.owner);
  if(it==pendingJoins_.end()||!Same(it->second.binding,b))return false;
  pendingJoins_.erase(it);return true;
 }
 size_t PendingJoins()const{return pendingJoins_.size();}
 bool Register(const Binding& b,uint64_t revision,const char* account){
  if(!CanRegister(b,revision,account))return false;
  auto& e=entries_[b.owner];e.binding=b;e.account=Account(account);e.initialRevision=revision;return true;
 }
 // Legacy PK ledger is a separate durable operation. Its native ingress
 // must still belong to an authenticated, currently connected World route.
 bool HasLivePkRoute(uint32_t owner,Route route)const{
  auto it=entries_.find(owner);
  if(it==entries_.end()||!accepting_||!Original(route)||!connected_.count(route.server))return false;
  const auto& e=it->second;
  return !e.disconnected&&Equal(e.binding.route,route)&&
    (e.phase==Idle||(e.phase==Terminal&&Success(e.result)&&!e.request.logout));
 }
 bool CanUsePkRoute(const Binding& binding,uint64_t revision)const{
  if(!Endpoint(binding.owner)||!binding.session||revision>=INT64_MAX)return false;
  auto it=entries_.find(binding.owner);
  if(it==entries_.end())return false;
  const auto& e=it->second;
  if(!HasLivePkRoute(binding.owner,e.binding.route)||e.binding.session!=binding.session||
     !Allowed(e.binding.route,binding.route)||revision<e.initialRevision)return false;
  // The ledger's existing SQL revision guard checks exact state; an external
  // PK commit can advance it beyond the last ordinary save receipt.
  return e.phase==Idle||revision>=(uint64_t)e.result.revision;
 }
 bool AccountMatches(const Entry<Job>& e,const char* account)const{
  const auto name=Account(account);return !name.empty()&&name==e.account;
 }
 ProbeResult Probe(const Request& r,Entry<Job>*& e){
  e=nullptr;const auto& i=r.identity;
  if(!accepting_||!Valid(i))return Denied;
  auto it=entries_.find(i.binding.owner);if(it==entries_.end())return Denied;
  auto& v=it->second;
  if(v.disconnected||v.binding.session!=i.binding.session||!Allowed(v.binding.route,i.binding.route))return Denied;
  if(v.phase!=Idle&&Same(v.request,r)){
   e=&v;return v.phase==Prepared?RetryPrepared:v.phase==Admitted?RetryAdmitted:RetryTerminal;
  }
  if(v.phase==Prepared||v.phase==Admitted)return Denied;
  if(v.phase==Terminal&&(!Success(v.result)||i.revision<=v.request.identity.revision||i.id==v.request.identity.id))return Denied;
  if(i.revision<v.initialRevision)return Denied;
  if(outstanding_>=MaxOutstanding)return Busy;
  e=&v;return Fresh;
 }
 bool Prepare(const Request& r,std::unique_ptr<Job> job,Entry<Job>*& e){
  if(!job||HasId(r.pairId)||Probe(r,e)!=Fresh)return false;
  e->request=r;e->result={};e->job=std::move(job);e->phase=Prepared;++outstanding_;return true;
 }
 // Pair admission and completion are all-or-nothing under the delivery lock.
 // An ordinary save cannot enter either admitted owner or retry its pair as
 // an independent request. The caller publishes one durable paired file.
 bool PairEntries(const Request& a,const Request& b,Entry<Job>*& x,Entry<Job>*& y) {
  x=y=nullptr;
  if(!HasId(a.pairId)||a.pairId!=b.pairId||a.tagged||b.tagged||a.logout||b.logout||
     a.identity.binding.owner==b.identity.binding.owner||
     a.identity.binding.session==b.identity.binding.session||
     a.identity.binding.route.server!=b.identity.binding.route.server||
     Equal(a.identity.binding.route,b.identity.binding.route)||
     !Original(a.identity.binding.route)||!Original(b.identity.binding.route)||
     a.identity.id==b.identity.id||a.identity.id==a.pairId||b.identity.id==b.pairId)
     return false;
  const auto ap=Probe(a,x),bp=Probe(b,y);
  return x&&y&&x!=y&&x->account!=y->account&&ap==Fresh&&bp==Fresh&&outstanding_<=MaxOutstanding-2;
 }
 bool AdmitPair(const Request& a,const Request& b){
  Entry<Job>* x=nullptr;Entry<Job>* y=nullptr;
  if(!PairEntries(a,b,x,y))return false;
  x->request=a;y->request=b;x->result={};y->result={};
  x->phase=y->phase=Admitted;outstanding_+=2;return true;
 }
 bool CompletePair(const Request& a,const Request& b,const Result& ra,const Result& rb,bool* notify=nullptr){
  if(notify)*notify=false;
  if(!HasId(a.pairId)||a.pairId!=b.pairId||a.identity.binding.owner==b.identity.binding.owner||
     ra.outcome!=rb.outcome||outstanding_<2||!Valid(a.identity,ra)||!Valid(b.identity,rb))return false;
  auto x=entries_.find(a.identity.binding.owner),y=entries_.find(b.identity.binding.owner);
  if(x==entries_.end()||y==entries_.end()||x->second.phase!=Admitted||y->second.phase!=Admitted||
     !Same(x->second.request,a)||!Same(y->second.request,b))return false;
  const bool send=CanNotify(x->second)&&CanNotify(y->second);
  x->second.result=ra;y->second.result=rb;x->second.phase=y->second.phase=Terminal;outstanding_-=2;
  if(x->second.disconnected&&Success(ra))entries_.erase(x);
  if(y->second.disconnected&&Success(rb))entries_.erase(y);
  if(notify)*notify=send;return true;
 }
 bool Admit(Entry<Job>& e){
  if(e.phase!=Prepared||e.job)return false;
  e.phase=Admitted;return true;
 }
 // All callers hold the delivery lock. A publisher consumes ownership and
 // nulls the pointer only on success, after journal persistence.
 bool CanNotify(const Entry<Job>& e) const {
  return accepting_&&!e.disconnected&&connected_.count(e.binding.route.server)!=0;
 }
 template<class Publish> bool PublishPrepared(Entry<Job>& e,Publish publish){
  if(e.phase!=Prepared||!e.job)return false;
  Job* job=e.job.release();
  const bool ok=publish(job,CanNotify(e));
  if(!ok){e.job.reset(job);return false;}
  return Admit(e);
 }
 template<class Publish> size_t RetryPreparedJobs(Publish publish){
  size_t remaining=0;
  for(auto& x:entries_){
   auto& e=x.second;
   if(e.phase==Prepared&&!PublishPrepared(e,publish))++remaining;
  }
  return remaining;
 }
 // Network shutdown prevents new admissions, not the durable drain of jobs
 // already prepared. Preserve disconnected and stale entries as before.
 void StopAccepting(){
  accepting_=false;
  while(!connected_.empty())Disconnect(*connected_.begin());
 }
 bool Complete(const Identity& id,const Result& r,bool* notify=nullptr){
  if(notify)*notify=false;
  auto it=entries_.find(id.binding.owner);
  if(it==entries_.end())return false;
  auto& e=it->second;
  if(e.phase!=Admitted||HasId(e.request.pairId)||!Same(e.request.identity,id)||!Valid(id,r)||!outstanding_)return false;
   if(Success(r)&&((e.request.guildRejoinExpiry[0]!=0||e.request.guildRenameId!=0)!=(r.guildRejoinOutcome!=0)))return false;
  if((r.guildRenamePublication!=0)!=(Success(r)&&e.request.guildRenameId!=0&&r.guildRejoinOutcome==1))return false;
  if(notify)*notify=CanNotify(e);
  e.result=r;e.phase=Terminal;--outstanding_;
  if(e.disconnected&&Success(r))entries_.erase(it);
  return true;
 }
 bool CancelIdle(const Binding& b){
  auto it=entries_.find(b.owner);
  if(it==entries_.end()||it->second.phase!=Idle||!Same(it->second.binding,b))return false;
  entries_.erase(it);return true;
 }
 bool ReleaseLogout(const Identity& i){
  if(!Valid(i))return false;
  for(const auto& done:released_)if(Same(done,i))return true;
  auto it=entries_.find(i.binding.owner);
  if(it==entries_.end())return false;
  auto& e=it->second;
  if(e.phase!=Terminal||!e.request.logout||!Success(e.result)||!Same(e.request.identity,i))return false;
  released_.push_back(i);
  if(released_.size()>MaxReleased)released_.pop_front();
  entries_.erase(it);return true;
 }
 void Disconnect(uint32_t server){
  connected_.erase(server);
  for(auto it=pendingJoins_.begin();it!=pendingJoins_.end();)
   if(it->second.binding.route.server==server)it=pendingJoins_.erase(it);else ++it;
  for(auto it=released_.begin();it!=released_.end();)
   if(it->binding.route.server==server)it=released_.erase(it);else ++it;
  for(auto it=entries_.begin();it!=entries_.end();){
   auto& e=it->second;
   if(e.binding.route.server!=server){++it;continue;}
   if(e.phase==Idle||(e.phase==Terminal&&Success(e.result)))it=entries_.erase(it);
   else{e.disconnected=true;++it;} // preserve unresolved/prepared snapshots
  }
 }
};
inline bool CanRetire(bool registered,bool finalLogout,bool terminalSuccess,bool awaiting,
                      bool dirty,bool pendingClaim,bool pendingDeath,bool pendingPk,
                      size_t outstanding,uint64_t revision,uint64_t committed){
 return registered&&finalLogout&&terminalSuccess&&!awaiting&&!dirty&&!pendingClaim&&!pendingDeath&&!pendingPk&&
        !outstanding&&revision==committed;
}
}
#endif
