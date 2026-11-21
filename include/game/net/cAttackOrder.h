// cAttackOrder: a unit's order with a second target;
// cOccupyCapturePointOrder queues one while it is engaged.
#ifndef GAME_CATTACKORDER_H
#define GAME_CATTACKORDER_H

#include "game/gtypes.h"
#include "game/net/cTargetOrder.h"

class cTargetOrder;
class cUnitObjectTable;
class cWorldObject;
struct sVector4;

class cMoveFailedMessage;
class cDestroyableObject;

extern cMsgClassId gAttackOrderMsgClassId;                // handler list of this class (parent gOrderMsgClassId)

class cAttackOrder : public cTargetOrder {
public:
    cAttackOrder(cOrderUnit*, int, cReflect*, const sVector4*);   // aim: an optional position
    virtual ~cAttackOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual f32 getActionWeight();
    virtual int getLinkGroup();
    virtual int isFlanking();
    virtual void setCoverValue(int);                         // stores the argument in mCoverBits
    virtual sActionData* getActionData() const;

    bool onMessage(cMoveFailedMessage* msg);              // asks the owner whether the target is still reachable

  f32 mNextCoverTime;                          // the constructor stores a time (0.25 after the clock)
    union {
        s32 mCoverBits;                                 // setCoverValue stores its argument here
        cDestroyableObject* mpCover;                // the cover object the unit took
    };
    u8 pad_A4[4];
    sVector4 mAimPosition;                     // the constructor's last argument, when given
    u8 mbAimPositionSet;                           // set with mAimPosition
    u8 mbCoverReached;
    u8 mbFlankingCover;
    u8 pad_BB;
    f32 mLastReachTime;                          // the constructor stores the clock
};

extern "C" {
int orderFindSpotBesideObject(cAttackOrder* order, cWorldObject* object, const sVector4*, sVector4* out);  // the third argument is not read
int orderHasClearLineToObject(cAttackOrder* order, sVector4* spot, cWorldObject* object);
int orderTakeCover(cAttackOrder* order, cUnitObjectTable* objects);
void orderSelectWeapon(cTargetOrder* order);
}
#endif
