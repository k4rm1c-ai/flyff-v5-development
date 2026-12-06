#ifndef V5_PK_WORLD_PROJECTION_179_H
#define V5_PK_WORLD_PROJECTION_179_H

#include "PkGroundWire160.h"
#include <vector>

// A projected save is serialized from a separate mover. The live owner keeps
// the item until the exact SQL receipt has committed and retired its journal.
namespace PkWorldProjection179 {
inline BOOL OwnerWithoutItem(CUser* owner,DWORD slot,DWORD itemId,DWORD serial,
                             std::vector<BYTE>& snapshot) {
    if(!owner || !owner->GetWorld())return FALSE;
    owner->Lock(theLineFile);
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
    CItemElem* planned=projected.m_Inventory.GetAtId(slot);
    if(!planned || planned->m_dwItemId!=itemId ||
       planned->m_dwSerialNumber!=serial) {
        owner->Unlock(theLineFile);return FALSE;
    }
    int removedPart=-1;
    for(int part=0;part<MAX_HUMAN_PARTS;++part)
        if(projected.m_Inventory.GetEquip(part)==planned){removedPart=part;break;}
    const bool shiftLeft=removedPart==PARTS_RWEAPON &&
        projected.m_Inventory.GetEquip(PARTS_LWEAPON)!=NULL;
    projected.m_Inventory.RemoveAtId(slot);
#ifdef __XDUALEQUIP
    if(shiftLeft)projected.m_Inventory.Swap(
        projected.m_Inventory.GetSize()+PARTS_LWEAPON,
        projected.m_Inventory.GetSize()+PARTS_RWEAPON);
#endif
    CAr out;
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
