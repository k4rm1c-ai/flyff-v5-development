#ifndef V5_PK_WORLD_PROJECTION_179_H
#define V5_PK_WORLD_PROJECTION_179_H

#include "PkGroundWire160.h"
#include "../Database/PkInventoryCloneV1.h"
#include <vector>

// A projected save is serialized from a separate mover. The live owner keeps
// the item until the exact SQL receipt has committed and retired its journal.
namespace PkWorldProjection179 {
inline BOOL OwnerWithoutItem(CUser* owner,DWORD slot,DWORD itemId,DWORD serial,
                             std::vector<BYTE>& snapshot) {
    if(!owner || !owner->GetWorld())return FALSE;
    owner->Lock(theLineFile);
    CWorld* saveWorld=owner->GetWorld();
    if(!saveWorld||!saveWorld->VecInWorld(owner->GetPos()))
    {owner->Unlock(theLineFile);return FALSE;}
    const DWORD saveWorldId=saveWorld->GetID();
    CItemElem* live=owner->m_Inventory.GetAtId(slot);
    if(!live || live->m_dwItemId!=itemId || live->m_dwSerialNumber!=serial) {
        owner->Unlock(theLineFile);return FALSE;
    }
    CAr sourceOut;
    CObj::LockMethod(METHOD_NONE,__LINE__,__FILE__);
    owner->Serialize(sourceOut);
    CObj::UnlockMethod(__LINE__,__FILE__);
    int sourceSize=0;LPBYTE sourceBytes=sourceOut.GetBuffer(&sourceSize);
    if(!sourceBytes || sourceSize<=0 || sourceSize>(int)PkGroundWire160::kMaxSnapshot) {
        owner->Unlock(theLineFile);return FALSE;
    }
    CAr sourceIn(sourceBytes,sourceSize);CMover projected;
    projected.Serialize(sourceIn);
    if(sourceIn.IsOverrun() || sourceIn.GetRemaining()!=0 ||
       projected.m_idPlayer!=owner->m_idPlayer) {
        owner->Unlock(theLineFile);return FALSE;
    }
    if(!PkInventoryCloneV1::RemoveExact(projected.m_Inventory,slot,itemId,serial,
                                      MAX_HUMAN_PARTS,PARTS_RWEAPON,PARTS_LWEAPON))
    {owner->Unlock(theLineFile);return FALSE;}
    if(!saveWorld->VecInWorld(projected.GetPos()))
    {owner->Unlock(theLineFile);return FALSE;}
    CAr out;
    // Internal World/DB PK snapshot: character world is independent
    // from the immutable ground event's death-site coordinates.
    out<<saveWorldId;
    CObj::LockMethod(METHOD_NONE,__LINE__,__FILE__);
    projected.Serialize(out);
    CObj::UnlockMethod(__LINE__,__FILE__);
    owner->m_playTaskBar.Serialize(out);
    owner->m_Messenger.Serialize(out);
    out<<owner->GetFlyTime();
    int size=0;LPBYTE bytes=out.GetBuffer(&size);
    if(!bytes || size<=0 || size>(int)PkGroundWire160::kMaxSnapshot) {
        owner->Unlock(theLineFile);return FALSE;
    }
    snapshot.assign(bytes,bytes+size);
    owner->Unlock(theLineFile);
    return TRUE;
}
// Assignment drops serialized object-ID/trade metadata. Construct the
// visible ground object from the exact committed bytes instead.
inline BOOL ReadCommittedGround(const std::vector<BYTE>& payload,CItemElem& item,
                                DWORD itemId,DWORD serial)
{
    if(payload.empty()||payload.size()>PkGroundWire160::kMaxItemPayload)return FALSE;
    CAr in(const_cast<BYTE*>(&payload[0]),(u_int)payload.size());
    item.Serialize(in);
    if(in.IsOverrun()||in.GetRemaining()!=0||item.m_dwItemId!=itemId||
       item.m_dwSerialNumber!=serial||item.m_dwItemType!=ITYPE_ITEM||
       item.m_bEquip||item.m_nItemNum<=0||!item.GetProp())return FALSE;
    CAr out;item.Serialize(out);
    int size=0;LPBYTE bytes=out.GetBuffer(&size);
    return !out.IsOverrun()&&bytes&&size==(int)payload.size()&&
        !memcmp(bytes,&payload[0],size);
}
inline BOOL GroundPayload(const CItemElem* live,std::vector<BYTE>& payload,
                          BYTE& socketCount,DWORD cards[SocketPayloadV3::Physical]) {
    if(!live || live->m_nItemNum<=0 || !live->m_dwItemId)return FALSE;
    CItemElem ground=*live;ground.m_bEquip=FALSE;
    CAr out;ground.Serialize(out);
    int size=0;LPBYTE bytes=out.GetBuffer(&size);
    if(!bytes || size<=0 || size>(int)PkGroundWire160::kMaxItemPayload)return FALSE;
    payload.assign(bytes,bytes+size);
    memset(cards,0,sizeof(DWORD)*SocketPayloadV3::Physical);socketCount=0;
#ifdef __PIERCING_SM_TIME
    if(ground.m_piercingInfo.nPiercedSize<0 ||
       ground.m_piercingInfo.nPiercedSize>MAX_PIERCING ||
       ground.m_piercingInfo.nPiercedSize>SocketPayloadV3::Physical)return FALSE;
    socketCount=(BYTE)ground.m_piercingInfo.nPiercedSize;
    for(int i=0;i<socketCount;++i)cards[i]=ground.m_piercingInfo.adwItemId[i];
#endif
    return TRUE;
}
}
#endif
