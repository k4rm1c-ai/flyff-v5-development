#ifndef __GROUND_PICKUP_RIGHTS_120_H__
#define __GROUND_PICKUP_RIGHTS_120_H__
class CMover;
class CItem;
// Call while the ground item is locked. This checks ownership only;
// the existing CAIHuman arrival path remains the sole pickup commit path.
BOOL CanOwnerTakeGroundItem( CMover* pOwner, CItem* pItem );
// Returns TRUE once the original player pickup handling has completed.
// Caller must pass the actual owner mover, never the visual pet mover.
BOOL ProcessGroundItemPickup121( CMover* pOwner, CItem* pGroundItem, int& nErrorSeq );
#endif
