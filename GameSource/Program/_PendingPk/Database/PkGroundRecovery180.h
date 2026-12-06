#ifndef V5_PK_GROUND_RECOVERY_DB_180_H
#define V5_PK_GROUND_RECOVERY_DB_180_H
#include "../../_Database/SavePair179Fvs2.h"
#include "PkGroundWire161.h"
#include <vector>
#include <string>
#include <float.h>
namespace PkGroundRecoveryDb180 {
static const size_t MAX_ROWS=8,MAX_PACKET=256*1024,MAX_ITEM=16384;
struct Row {
 BYTE eventId[16],payloadHash[32];DWORD ownerId,itemId,serial,worldId,layer;
 ULONGLONG sourceRevision;BYTE payloadVersion,socketCount,rightsKind;
 DWORD cards[SocketPayloadV3::Physical];float x,y,z;__int64 createdMs,expiresMs;
 std::vector<BYTE> item;
};
inline int Nibble(char c) {
 if(c>='0'&&c<='9')return c-'0';
 if(c>='a'&&c<='f')return c-'a'+10;
 if(c>='A'&&c<='F')return c-'A'+10;
 return -1;
}
inline BOOL Hex(const std::string& s,std::vector<BYTE>& out) {
 if(s.size()%2 || s.size()>MAX_ITEM*2)return FALSE;
 out.clear();out.reserve(s.size()/2);
 for(size_t i=0;i<s.size();i+=2){int a=Nibble(s[i]),b=Nibble(s[i+1]);if(a<0||b<0)return FALSE;out.push_back((BYTE)((a<<4)|b));}
 return TRUE;
}
inline BOOL Guid(const char* s,BYTE out[16]) {
 if(!s||strlen(s)!=36||s[8]!='-'||s[13]!='-'||s[18]!='-'||s[23]!='-')return FALSE;
 int count=0;
 for(int i=0;i<36;) {
  if(i==8||i==13||i==18||i==23){++i;continue;}
  const int a=Nibble(s[i++]),b=Nibble(s[i++]);
  if(a<0||b<0||count>=16)return FALSE;
  out[count++]=(BYTE)((a<<4)|b);
 }
 return count==16&&PkGroundWire161::HasId(out,16);
}
inline BOOL Read(CQuery& q,Row& r) {
 char id[40],hash[65],part[6001];
 if(!q.GetBoundedStr("event_id",id,sizeof(id)) || !Guid(id,r.eventId) ||
    !q.GetBoundedStr("payload_hash",hash,sizeof(hash)))return FALSE;
 std::vector<BYTE> decoded;
 if(!Hex(hash,decoded)||decoded.size()!=32)return FALSE;
 memcpy(r.payloadHash,&decoded[0],32);
 const __int64 owner=q.GetInt64("owner_player_id"),rev=q.GetInt64("source_revision");
 const __int64 itemId=q.GetInt64("item_id"),serial=q.GetInt64("item_serial");
 const int length=q.GetInt("payload_len"),version=q.GetInt("payload_version");
 if(owner<=0||owner>0xffffffffLL||rev<0||itemId<=0||itemId>0xffffffffLL||
    serial<0||serial>0xffffffffLL||length<=0||length>(int)MAX_ITEM||!SocketPayloadV3::Capacity(version))return FALSE;
 r.ownerId=(DWORD)owner;r.sourceRevision=(ULONGLONG)rev;r.itemId=(DWORD)itemId;
 r.serial=(DWORD)serial;r.payloadVersion=(BYTE)version;
 std::string all;
 for(int i=0;i<6;++i){char name[16];sprintf_s(name,"payload%d",i);
    if(!q.GetBoundedStr(name,part,sizeof(part)))return FALSE;all+=part;}
 if(all.size()!=(size_t)length*2 || !Hex(all,r.item)||r.item.size()!=(size_t)length)return FALSE;
 BYTE computed[32];if(!SavePair179::HashBytes(r.item,computed)||
    memcmp(computed,r.payloadHash,32))return FALSE;
 const int sockets=q.GetInt("socket_count");if(sockets<0||sockets>SocketPayloadV3::Capacity(version))return FALSE;
 r.socketCount=(BYTE)sockets;
 for(int i=0;i<SocketPayloadV3::Physical;++i){char name[12];sprintf_s(name,"card%d",i);int card=q.GetInt(name);
    if(card<0||card>65535||(i>=sockets&&card!=0))return FALSE;r.cards[i]=(DWORD)card;}
 const __int64 world=q.GetInt64("world_id"),layer=q.GetInt64("world_layer");
 if(world<=0||world>0xffffffffLL||layer<0||layer>0xffffffffLL)return FALSE;
 r.worldId=(DWORD)world;r.layer=(DWORD)layer;
 r.x=q.GetFloat("pos_x");r.y=q.GetFloat("pos_y");r.z=q.GetFloat("pos_z");
 const int rights=q.GetInt("rights_kind");if(rights!=0||!_finite(r.x)||!_finite(r.y)||!_finite(r.z))return FALSE;
 r.rightsKind=(BYTE)rights;r.createdMs=q.GetInt64("created_ms");r.expiresMs=q.GetInt64("expires_ms");
 if(r.createdMs<0||r.expiresMs<=r.createdMs||r.expiresMs-r.createdMs>600000)return FALSE;
 CAr itemAr(&r.item[0],static_cast<u_int>(r.item.size()));CItemElem item;item.Serialize(itemAr);
 if(itemAr.IsOverrun()||itemAr.GetRemaining()!=0||item.m_dwItemId!=r.itemId||
    item.m_dwSerialNumber!=r.serial||item.m_bEquip||item.m_nItemNum<=0||
    item.m_piercingInfo.nPiercedSize!=sockets)return FALSE;
 for(int i=0;i<sockets;++i)if(item.m_piercingInfo.adwItemId[i]!=r.cards[i])return FALSE;
 return TRUE;
}
inline size_t WireSize(const Row& r){return 16+4+8+4+4+1+4+r.item.size()+32+1+SocketPayloadV3::WireCards(r.payloadVersion)*4+4+4+3*4+1+8+8;}
inline void Write(CAr& ar,const Row& r) {
 ar.Write(r.eventId,16);ar<<r.ownerId;ar.Write(&r.sourceRevision,8);
 ar<<r.itemId<<r.serial<<r.payloadVersion;
 DWORD n=(DWORD)r.item.size();ar<<n;ar.Write(&r.item[0],n);
 ar.Write(r.payloadHash,32);ar<<r.socketCount;
 for(int i=0;i<SocketPayloadV3::WireCards(r.payloadVersion);++i)ar<<r.cards[i];
 ar<<r.worldId<<r.layer<<r.x<<r.y<<r.z<<r.rightsKind;
 ar.Write(&r.createdMs,8);ar.Write(&r.expiresMs,8);
}
}
#endif
