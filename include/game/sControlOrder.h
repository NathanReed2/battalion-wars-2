// An order of a unit's movement controller (cMovementController; moveGetCurrentOrder gives the current one).
#ifndef GAME_SCONTROLORDER_H
#define GAME_SCONTROLORDER_H

#include "game/gtypes.h"
#include "game/sVector4.h"
#include "game/sTileRef.h"
#include "game/cPathWorldQuery.h"

// A waypoint of an order's path (pathItemGetPosition gives its position).
struct sPathItem {
  u8 mType;                        // orderPathSetItemKey stores a key {type, id} into an item
  u8 pad_01[3];
  int mId;
};

// The path a move order follows: its type, the number of points and the points (8 bytes each).
struct sOrderPath {
  int mType;
  u8 mCount;
  u8 pad_05[3];
  sPathItem mItems[60];            // orderPathClear clears them

    // the point at index, kept inside the path (0 when the path is empty).
    // The point comes back writable: pathItemGetPosition and the key helpers take sPathItem*.
    sPathItem* getItem(s32 index) const {
        if (mCount == 0) {
            return 0;
        }
        int last = mCount - 1;
        index = index < last ? index : last;
        return (sPathItem*)&mItems[index];
    }

    // the last point (0 when the path is empty)
    sPathItem* getLastItem() {
        if (mCount == 0) {
            return 0;
        }
        int last = mCount - 1;
        return &mItems[last];
    }
};

struct sControlOrder {
    sControlOrder(cPathWorldQuery* query);         // (cPathSearch)

  void** mpVtable;
  u8 pad_004[4];
  cPathWorldQuery mQuery;            // the query the order was made from
  int mKind;                      // 2: move to a position
  sOrderPath mPath;
  u8 mbShortened;
  u8 pad_275[3];
  u32 mCreationFrame;                    // gGameFrame at construction
  u8 mbPathReachesDestination;                     // orderSetPathReachesDestination
  u8 pad_27D[3];

};

// the path functions of cPathSearch
extern "C" {
void orderGetPathPosition(const sControlOrder* order, sVector4* position, u8 index, int arg, int arg2);
f32 orderWalkAlongPath(sControlOrder* order, sVector4* position, u16* index, int turn, f32 distance);
void orderGetLegDirections(sControlOrder* order, const sVector4* position, u16 index, f32* before, f32* after);
u16 orderFindReachedLeg(sControlOrder* order, u16 index, const sVector4* position);
u16 orderAdvanceLeg(sControlOrder* order, f32 radiusSq, f32 arg, int index, const sVector4* position);
u16 orderSelectNextLeg(const sControlOrder* order, u16 index, const sVector4* position, f32 radiusSq, f32 arg);
u16 orderFindFirstAdvancingLeg(sControlOrder* order, u16 index, const sVector4* position, f32 radiusSq);
void pathItemGetPosition(sPathItem* item, sVector4* out, int flag);
}

// an order that moves the unit along a path (kind 2) of type 1 or 2
static inline int isTravelOrder(const sControlOrder* order) {
    int result = 0;
    if (order->mKind == 2) {
        int travel = order->mPath.mType == 1 || order->mPath.mType == 2;
        if (travel) {
            result = 1;
        }
    }
    return result;
}

#endif
