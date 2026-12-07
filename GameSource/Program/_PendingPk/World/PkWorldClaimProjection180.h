#ifndef V5_PK_WORLD_CLAIM_PROJECTION_180_H
#define V5_PK_WORLD_CLAIM_PROJECTION_180_H

#include "PkGroundWire160.h"
#include <vector>
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")

namespace PkWorldClaimProjection180 {
inline BOOL Hash(const std::vector<BYTE>& bytes,BYTE out[32]) {
    if(bytes.empty()||!out)return FALSE;
    BCRYPT_ALG_HANDLE algorithm=0;
    if(!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&algorithm,
        BCRYPT_SHA256_ALGORITHM,NULL,0)))return FALSE;
    const NTSTATUS status=BCryptHash(algorithm,NULL,0,
        const_cast<BYTE*>(&bytes[0]),(ULONG)bytes.size(),out,32);
    BCryptCloseAlgorithmProvider(algorithm,0);
    return BCRYPT_SUCCESS(status)?TRUE:FALSE;
}
inline BOOL RecipientWithGround(CUser* owner,const CItemElem* ground,
                                std::vector<BYTE>& snapshot,DWORD& addedSlot,DWORD& addedIndex) {
    if(!owner||!ground||ground->m_bEquip||ground->m_nItemNum<=0)
        return FALSE;
    CItemElem accepted=*ground;
    if(!accepted.GetProp())return FALSE;
    owner->Lock(theLineFile);
    CWorld* saveWorld=owner->GetWorld();
    if(!saveWorld||!saveWorld->VecInWorld(owner->GetPos()))
    {owner->Unlock(theLineFile);return FALSE;}
    const DWORD saveWorldId=saveWorld->GetID();
    CAr sourceOut;
    CObj::LockMethod(METHOD_NONE,__LINE__,__FILE__);
    owner->Serialize(sourceOut);
    CObj::UnlockMethod(__LINE__,__FILE__);
    int sourceSize=0;LPBYTE source=sourceOut.GetBuffer(&sourceSize);
    if(!source||sourceSize<=0||sourceSize>(int)PkGroundWire160::kMaxSnapshot) {
        owner->Unlock(theLineFile);return FALSE;
    }
    CAr input(source,sourceSize);CMover projected;projected.Serialize(input);
    if(input.IsOverrun()||input.GetRemaining()!=0||
       projected.m_idPlayer!=owner->m_idPlayer) {
        owner->Unlock(theLineFile);return FALSE;
    }
    DWORD freeSlot=NULL_ID,freeIndex=NULL_ID;
    for(DWORD i=0;i<projected.m_Inventory.m_dwIndexNum;++i) {
        const DWORD slot=projected.m_Inventory.m_apIndex[i];
        if(slot<projected.m_Inventory.m_dwItemMax &&
           projected.m_Inventory.m_apItem[slot].IsEmpty()) {
            freeSlot=slot;freeIndex=i;break;
        }
    }
    if(freeSlot==NULL_ID||freeIndex==NULL_ID) {
        owner->Unlock(theLineFile);return FALSE;
    }
    projected.m_Inventory.m_apItem[freeSlot]=accepted;
    projected.m_Inventory.m_apItem[freeSlot].m_dwObjId=freeSlot;
    projected.m_Inventory.m_apItem[freeSlot].m_dwObjIndex=freeIndex;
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
    if(!bytes||size<=0||size>(int)PkGroundWire160::kMaxSnapshot) {
        owner->Unlock(theLineFile);return FALSE;
    }
    snapshot.assign(bytes,bytes+size);addedSlot=freeSlot;addedIndex=freeIndex;
    owner->Unlock(theLineFile);return TRUE;
}
}
#endif
