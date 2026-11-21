// The order of a troop a player's controller takes (cOrder::onMessage
// creates it beside the vehicle and building control orders): the action state is ACTION_STATE_PLAYER_IS_TROOP; the update
// reads the pad and pushes the player jump / roll / combat dive / swim orders. It also takes a cover slot of a destroyable
// object (destroyableObjectOccupyCoverSlot / destroyableObjectVacateCoverSlot): one part of it.
#ifndef GAME_CTROOPCONTROLORDER_H
#define GAME_CTROOPCONTROLORDER_H

#include "game/gtypes.h"
#include "game/net/cOrder.h"
#include "game/sAngleFollower.h"
#include "game/net/cMsgNode.h"

class cPlayerController;
class cTroopAnimationStateMachine;
struct sVector4;

class cOutOfBoundsMessage;
class cFallingMessage;
class cDestroyableObject;
class cAttachedWeapon;

extern cMsgClassId gTroopControlOrderMsgClassId;                    // handler list of this class (parent: the base's list gOrderMsgClassId)

class cTroopControlOrder : public cOrder {
public:
    cTroopControlOrder(cOrderUnit* owner);
    virtual ~cTroopControlOrder();
    virtual void* getClassId();
    virtual bool update(f32);
    virtual f32 getDamageScale(int) const;
    virtual void* findCoverAgainst(const sVector4*) const;
    virtual int isInHighCover();
    virtual f32 getCoverProgress() const;
    virtual int getOrderType() const;
    virtual bool aimAndFire(cAttachedWeapon* weapon, f32);   // aims the weapon and fires; the answer says the unit is busy (the float is the frame time, passed by update, unused)

    MSG_HANDLER(cTroopControlOrder, cOutOfBoundsMessage, onOutOfBoundsMessage)
    MSG_HANDLER(cTroopControlOrder, cFallingMessage, onFallingMessage)
    void setCover(cDestroyableObject* cover, u8 slot);   // takes the slot
    void releaseCover();

  u8 mbAimPoseSet;
  u8 mbInCover;                           // nonzero: getDamageScale is 0.75, getCoverProgress counts down the cover timeout
  u8 mbMovingToCover;
  u8 mbLastAimLocked;                           // the controller's aim lock flag of the last update
  sAngleFollower mPitchFollower;               // passed to angleFollowerUpdate with the pitch
  f32 mPitchOffset;
  f32 mCoverTimeout;                          // the game time the reservation runs until (getCoverProgress)
  cDestroyableObject* mpCover;         // the object whose slot is reserved
  u8 mSlot;                            // the slot of mpCover
  u8 mbAimingAtPicked;
  u8 pad_76[2];
  f32 mLastJumpTime;
  u8 pad_7C[4];
};

extern "C" {
bool carrierQueryFlagCarrierWithSeat(sVector4* sphere, void* user);
bool coverIsSlotSuitable(cTroopControlOrder* self, cDestroyableObject* cover, u8 slot, int);
int carrierIsCarrierNear(cTroopControlOrder* self);
int coverSearchWithinRadius(cTroopControlOrder* self, f32 radius);
void weaponAimAtPickedTarget(cTroopControlOrder* self, cAttachedWeapon* weapon, cTroopAnimationStateMachine* animation, cPlayerController* pad, sVector4* aim);
}

#endif
