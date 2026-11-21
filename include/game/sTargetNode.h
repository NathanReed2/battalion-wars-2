// The order list's waypoint node and its place, apart from cMovementController.h: cFollowLeaderOrder.h needs the node
// only.
#ifndef GAME_STARGETNODE_H
#define GAME_STARGETNODE_H

#include "game/gtypes.h"
#include "game/sVectorXZ.h"
#include "game/cPoolItem.h"
#include "game/cGrowPoolListBase.h"
#include "game/fastSqrt.h"

// the ground distance from a to b
inline f32 flatDistance(const sVectorXZ& a, const sVectorXZ& b) {
    sVectorXZ diff;
    diff.set(a.x - b.x, a.z - b.z);
    return sqrtOf(diff.lengthSq());
}

// where a waypoint is and how far it reaches
struct sOrderPlace {
    // the scale parameter is reused for the result
    void setLength(const sVectorXZ& from, f32 scale) {
        if (scale > 0.0f) {
            scale = flatDistance(from, mPos) / scale;
            mSpeed = scale;
        } else {
            mSpeed = 0.0f;
        }
    }
    // to a new position, with no length; `to` is the caller's copy of it
    void moveTo(sVectorXZ& to, const sVectorXZ& from) {
        f32 z = from.z;
        f32 x = from.x;
        to.x = x;
        to.z = z;
        setLength(to, -1.0f);
        mPos.x = x;
        mPos.z = z;
    }

  sVectorXZ mPos;                  // the ground position getCurrentWaypoint's callers read
  sVectorXZ mDir;
  f32 mSpeed;
  f32 mLeaderSpeed;
};

// A waypoint the order list gives out (cFollowLink::getCurrentWaypoint), a pool element made by
// the order link manager and kept as a copy by cFollowLeaderOrder. Its inline constructor is reset(0).
class sTargetNode : public cPoolItem {
public:
    sTargetNode(f32 none = 0.0f) : mpNext(0), mpPrev(0) {
        reset(none);
    }
    virtual ~sTargetNode() {}
    static void operator delete(void* element) { cGrowPoolListBase::giveBack(element); }

    void moveTo(sVectorXZ& to, const sVectorXZ& from) {
        mPlace.moveTo(to, from);
    }
    // sOrderPlace::setLength on the node itself
    void setLength(const sVectorXZ& from, f32 scale) {
        if (scale > 0.0f) {
            scale = flatDistance(from, mPlace.mPos) / scale;
            mPlace.mSpeed = scale;
        } else {
            mPlace.mSpeed = 0.0f;
        }
    }
    void reset(f32 none) {
        sVectorXZ zero;
        zero.x = none;
        zero.z = none;
        setLength(zero, -1.0f);
        mPlace.mPos.x = none;
        mPlace.mPos.z = none;
        mPlace.mDir = zero;
        mPlace.mSpeed = 0.0f;
        mPlace.mLeaderSpeed = 3.402823466e+38f;
        mbSkipPlacement = 0;
    }

  sTargetNode* mpNext;             // the links of list A of cFollowerList
  sTargetNode* mpPrev;
  sOrderPlace mPlace;
  u8 mbSkipPlacement;
};

#endif
