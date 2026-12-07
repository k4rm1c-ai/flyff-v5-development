#ifndef __GROUND_PICKUP_RIGHTS_120_H__
#define __GROUND_PICKUP_RIGHTS_120_H__
class CMover;
class CItem;
class CItemBase;
// Call while the ground item is locked. This checks ownership only;
// the existing CAIHuman arrival path remains the sole pickup commit path.
BOOL CanOwnerTakeGroundItem( CMover* pOwner, CItem* pItem );
// Returns TRUE once the original player pickup handling has completed.
// Credit the actual owner; optional validated server pet suppresses owner pickup motion.
BOOL ProcessGroundItemPickup121( CMover* pOwner, CItem* pGroundItem, int& nErrorSeq, CMover* pLootPet=NULL, bool* credited=NULL );
#ifdef __WORLDSERVER
bool CanLooterPetReceive129(CMover* owner,CItemBase* item);
bool CanLooterPetTake129(CMover* owner,CItem* item);
#endif
#endif
