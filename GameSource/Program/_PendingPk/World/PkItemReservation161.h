#ifndef V5_PK_ITEM_RESERVATION_161_H
#define V5_PK_ITEM_RESERVATION_161_H
#include <map>
#include <stdint.h>
#include <set>
#include <string>
#include <vector>
#include <string.h>
namespace PkItemReservation161 {
struct Entry {
 DWORD owner,slot,itemId,serial,worldId,layer;float x,y,z; BYTE eventId[16];
 unsigned long long expectedRevision,committedRevision,session,generation,order,dispatchedExpAfter;
 int64_t expiresUnixMs;
 std::vector<BYTE> itemPayload,projectedOwnerSnapshot,packet;
 DWORD retryTick;
 bool dispatched,committed,applied;
 Entry():owner(0),slot(0),itemId(0),serial(0),worldId(0),layer(0),x(0),y(0),z(0),expectedRevision(0),committedRevision(0),session(0),generation(0),order(0),dispatchedExpAfter(0),expiresUnixMs(0),retryTick(0),dispatched(false),committed(false),applied(false){memset(eventId,0,16);}
};
class Book {
 std::map<std::string,Entry> entries;
 std::set< std::pair<DWORD,DWORD> > reservedSlots;
 unsigned long long nextOrder;
public:
 Book():nextOrder(0){}
 bool Reserve(const Entry& entry){
  if(!entry.owner||!entry.itemId||entry.itemPayload.empty()||entry.projectedOwnerSnapshot.empty())return false;
  const std::string key((const char*)entry.eventId,16);
  if(entries.count(key)||reservedSlots.count(std::make_pair(entry.owner,entry.slot)))return false;
  for(auto i=entries.begin();i!=entries.end();++i)
   if(i->second.owner==entry.owner &&
      (i->second.dispatched || i->second.session!=entry.session ||
       i->second.generation!=entry.generation))return false;
  Entry queued=entry;queued.order=++nextOrder;
  entries.insert(std::make_pair(key,queued));reservedSlots.insert(std::make_pair(entry.owner,entry.slot));return true;
 }
 bool FindCopy(const BYTE id[16],Entry& copy) const {
  if(!id)return false;
  std::map<std::string,Entry>::const_iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end())return false;copy=it->second;return true;
 }
 bool FindOwnerCopy(DWORD owner,Entry& copy) const {
  bool found=false;
  for(std::map<std::string,Entry>::const_iterator it=entries.begin();it!=entries.end();++it)
   if(it->second.owner==owner && !it->second.dispatched){
    if(!found || it->second.order<copy.order)copy=it->second;
    found=true;
   }
  return found;
 }
 bool ReplaceProjection(const BYTE id[16],const std::vector<BYTE>& snapshot){
  if(!id||snapshot.empty())return false;
  std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end()||it->second.dispatched)return false;
  it->second.projectedOwnerSnapshot=snapshot;return true;
 }
 bool RebasePending(DWORD owner,unsigned long long revision){
  if(!owner||revision>=0x7ffffffffffffffeULL)return false;
  for(auto i=entries.begin();i!=entries.end();++i)
   if(i->second.owner==owner && i->second.dispatched)return false;
  bool found=false;
  for(auto i=entries.begin();i!=entries.end();++i)
   if(i->second.owner==owner){
    i->second.expectedRevision=revision;found=true;
   }
  return found;
 }
 bool HasOwner(DWORD owner) const {
  for(std::map<std::string,Entry>::const_iterator it=entries.begin();it!=entries.end();++it)if(it->second.owner==owner)return true;
  return false;
 }
 // An unsent reservation may permit only its own death-time baseline
 // or revival/death save. Once dispatched, the exact revision must retire.
 bool AllowsSave(DWORD owner,unsigned long long session,unsigned long long generation,bool deathSaveAllowed) const {
  for(std::map<std::string,Entry>::const_iterator it=entries.begin();it!=entries.end();++it) {
   const Entry& e=it->second;
   if(e.owner!=owner)continue;
   if(!deathSaveAllowed||!session||!generation||e.session!=session||e.generation!=generation||e.dispatched||e.committed)return false;
  }
  return true;
 }
 bool Contains(DWORD owner,DWORD slot,DWORD serial) const {
  for(std::map<std::string,Entry>::const_iterator it=entries.begin();it!=entries.end();++it)
   if(it->second.owner==owner&&it->second.slot==slot&&it->second.serial==serial)return true;
  return false;
 }
 bool Dispatch(const BYTE id[16],DWORD owner,DWORD slot,DWORD serial){
  std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end()||it->second.owner!=owner||it->second.slot!=slot||it->second.serial!=serial||it->second.dispatched)return false;
  for(std::map<std::string,Entry>::const_iterator p=entries.begin();p!=entries.end();++p)
   if(p->second.owner==owner&&p->second.dispatched)return false;
  it->second.dispatched=true;return true;
 }
 bool SetPacket(const BYTE id[16],const BYTE* bytes,size_t count,DWORD nextTick,unsigned long long expAfter=0,int64_t expiry=0){
  if(!id||!bytes||!count||count>524288+16384+1024)return false;
  std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end()||!it->second.dispatched||it->second.committed)return false;
  if(!it->second.packet.empty()||expAfter>0x7fffffffffffffffULL)return false;
  it->second.packet.assign(bytes,bytes+count);it->second.dispatchedExpAfter=expAfter;it->second.expiresUnixMs=expiry;it->second.retryTick=nextTick;return true;
 }
 bool SetLocation(const BYTE id[16],DWORD world,DWORD layer,float x,float y,float z){
  if(!id||!world)return false;
  std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end()||it->second.committed)return false;
  it->second.worldId=world;it->second.layer=layer;
  it->second.x=x;it->second.y=y;it->second.z=z;return true;
 }
 bool DuePacket(DWORD owner,DWORD now,std::vector<BYTE>& bytes){
  for(std::map<std::string,Entry>::iterator it=entries.begin();it!=entries.end();++it)
   if(it->second.owner==owner&&it->second.dispatched&&!it->second.committed&&
      !it->second.packet.empty()&&(LONG)(now-it->second.retryTick)>=0){
    bytes=it->second.packet;it->second.retryTick=now+2000;return true;
   }
  return false;
 }
 bool Commit(const BYTE id[16],DWORD owner,DWORD slot,DWORD serial,unsigned long long revision){
  std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end()||it->second.owner!=owner||it->second.slot!=slot||it->second.serial!=serial||!it->second.dispatched||it->second.committed||
     it->second.expectedRevision>=0x7ffffffffffffffeULL||revision!=it->second.expectedRevision+1)return false;
  it->second.committed=true;it->second.committedRevision=revision;
  it->second.packet.clear();return true;
 }
 bool CanApply(const BYTE id[16],DWORD owner,DWORD slot,DWORD itemId,DWORD serial,unsigned long long revision,
               const BYTE* payload,size_t payloadSize) const {
  std::map<std::string,Entry>::const_iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end())return false;const Entry& e=it->second;
  return e.owner==owner&&e.slot==slot&&e.itemId==itemId&&e.serial==serial&&e.committed&&
         !e.applied&&e.committedRevision==revision&&payload&&payloadSize==e.itemPayload.size()&&
         !memcmp(payload,&e.itemPayload[0],payloadSize);
 }
 bool MarkApplied(const BYTE id[16],DWORD owner,unsigned long long revision){
  std::map<std::string,Entry>::iterator it=entries.find(std::string((const char*)id,16));
  if(it==entries.end()||it->second.owner!=owner||!it->second.committed||it->second.applied||it->second.committedRevision!=revision)return false;
  it->second.applied=true;reservedSlots.erase(std::make_pair(it->second.owner,it->second.slot));entries.erase(it);return true;
 }
 size_t CancelUnsent(DWORD owner){
  size_t removed=0;
  for(auto i=entries.begin();i!=entries.end();)
   if(i->second.owner==owner&&!i->second.dispatched){
    reservedSlots.erase(std::make_pair(i->second.owner,i->second.slot));
    i=entries.erase(i);++removed;
   }else ++i;
  return removed;
 }
 bool ReleaseRejected(const BYTE id[16]){
  const std::string key((const char*)id,16);std::map<std::string,Entry>::iterator it=entries.find(key);
  if(it==entries.end()||it->second.committed)return false;
  reservedSlots.erase(std::make_pair(it->second.owner,it->second.slot));entries.erase(it);return true;
 }
};
}
#endif
