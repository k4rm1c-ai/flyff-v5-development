#ifndef V5_PK_GROUND_RECOVERY_164_H
#define V5_PK_GROUND_RECOVERY_164_H
#include <vector>
#include <set>
#include <string>
#include <float.h>
#include "../../_Common/SocketPayloadV3.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
namespace PkGroundRecovery164 {
static const DWORD kMaxRows=8,kMaxPacket=262144,kMaxItem=16384;
struct Row {
 BYTE eventId[16],payloadSha256[32],payloadVersion,socketCount,rightsKind;
 DWORD ownerId,itemId,serial,cards[SocketPayloadV3::Physical],worldId,layer;
 ULONGLONG sourceRevision;
 float x,y,z;
 __int64 createdUnixMs,expiresUnixMs;
 std::vector<BYTE> item;
};
inline bool HasId(const BYTE* id,int n){for(int i=0;i<n;++i)if(id[i])return true;return false;}
inline bool HashMatches(const std::vector<BYTE>& bytes,const BYTE expected[32]) {
 BCRYPT_ALG_HANDLE alg=0;BCRYPT_HASH_HANDLE hash=0;BYTE actual[32]={0};
 bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,0,0)>=0;
 if(ok)ok=BCryptCreateHash(alg,&hash,0,0,0,0,0)>=0;
 if(ok)ok=BCryptHashData(hash,const_cast<BYTE*>(&bytes[0]),(ULONG)bytes.size(),0)>=0;
 if(ok)ok=BCryptFinishHash(hash,actual,32,0)>=0;
 if(hash)BCryptDestroyHash(hash);if(alg)BCryptCloseAlgorithmProvider(alg,0);
 return ok && !memcmp(actual,expected,32);
}
inline bool Read(CAr& ar,std::vector<Row>& rows,__int64 nowUnixMs) {
 rows.clear();
 if(ar.GetRemaining()>kMaxPacket)return false;
 DWORD status=0,count=0;ar>>status>>count;
 if(ar.IsOverrun() || count>kMaxRows || (status!=1 && status!=5) || (status==5 && count!=0))return false;
 std::vector<Row> pending;std::set<std::string> ids;
 for(DWORD n=0;n<count;++n){
  Row r={};DWORD length=0;
  ar.Read(r.eventId,16);ar>>r.ownerId;ar.Read(&r.sourceRevision,8);
  ar>>r.itemId>>r.serial>>r.payloadVersion>>length;
  if(ar.IsOverrun()||!length||length>kMaxItem||ar.GetRemaining()<length)return false;
  r.item.resize(length);ar.Read(&r.item[0],length);ar.Read(r.payloadSha256,32);
  ar>>r.socketCount;
  const int fields=SocketPayloadV3::WireCards(r.payloadVersion);
  if(ar.IsOverrun()||!fields)return false;
  for(int i=0;i<fields;++i)ar>>r.cards[i];
  ar>>r.worldId>>r.layer>>r.x>>r.y>>r.z>>r.rightsKind;
  ar.Read(&r.createdUnixMs,8);ar.Read(&r.expiresUnixMs,8);
  if(ar.IsOverrun()||!HasId(r.eventId,16)||!r.ownerId||!r.itemId||!r.worldId||
     r.sourceRevision>=0x7fffffffffffffffULL||
     !SocketPayloadV3::Valid(r.payloadVersion,r.socketCount,r.cards,SocketPayloadV3::Physical)||
     r.rightsKind!=0||!_finite(r.x)||!_finite(r.y)||!_finite(r.z)||
     r.createdUnixMs<0||r.expiresUnixMs<=r.createdUnixMs||
     r.expiresUnixMs-r.createdUnixMs>600000||r.expiresUnixMs<=nowUnixMs||
     !ids.insert(std::string((const char*)r.eventId,16)).second||!HashMatches(r.item,r.payloadSha256))return false;
  CAr itemAr(&r.item[0],(u_int)r.item.size());CItemElem item;item.Serialize(itemAr);
  if(itemAr.IsOverrun()||itemAr.GetRemaining()!=0||item.m_dwItemId!=r.itemId||
     item.m_dwSerialNumber!=r.serial||item.m_bEquip||item.m_nItemNum<=0||!item.GetProp())return false;
#ifdef __PIERCING_SM_TIME
  if(item.m_piercingInfo.nPiercedSize!=r.socketCount)return false;
  for(int i=0;i<r.socketCount;++i)if((DWORD)item.m_piercingInfo.adwItemId[i]!=r.cards[i])return false;
#endif
  pending.push_back(r);
 }
 if(ar.IsOverrun()||ar.GetRemaining()!=0)return false;
 rows.swap(pending);return status==1;
}
}
#endif
