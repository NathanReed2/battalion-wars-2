// A collectable item in the world: a cWorldObject that is also an element of a pool list.
// Its data comes from an sPickupBase; cPickupReflected is the level-file object that spawns one.
#ifndef GAME_CPICKUP_H
#define GAME_CPICKUP_H

#include "game/cWorldObject.h"
#include "game/cPoolItem.h"
#include "game/cGroundProbe.h"
#include "game/net/cEffectEmitter.h"
#include "game/cObjectCreateArgs.h"

class cUnit;
struct sVector4;

class cReflect;
class cTypeList;
class cClassDescriptor;
class cPickupReflected;
class sPickupBase;
class cOrderUnit;

class cPickup : public cWorldObject, public cPoolItem {
public:
    cPickup(sPickupBase* base, const sVector4* position, sVector4* velocity, int state, u16 flags);
    static void* operator new(unsigned long size);              // an element of the pool list
    virtual ~cPickup();
    virtual bool isKindOf(const cClassDescriptor*) const;
    virtual void draw();
    virtual int onUpdate();                                       // the per-frame update (0 / 1)
    virtual u8 getLifeState();                                        // the low byte of mState
    virtual u8* getGroundLightColour();                                      // &mProbe.mHit.mColour
    virtual void acceptVisitor(cPoolVisitor* visitor);                  // what cFixedPoolList::forEach calls

    static cReflect* create(const cObjectCreateArgs*);          // returns null
    static cTypeList sBaseTypes;
    static cClassDescriptor sClass;

  sPickupBase* mpBase;                 // the constructor's 2nd argument
  int mState;                          // ePickupState: 0 unspawned, 1 active; 3 for a collected coin
  u16 mFlags;                          // the constructor's last argument; bits 0x1, 0x10, 0x100 (toss) are tested
  u8 pad_92[6];
  cGroundProbe mProbe;
  f32 mSpinAngle;
  u32 mSoundHandle;                   // stores the handle of the base's mHitSoundBase started at mPosition
  sVector4 mVelocity;                   // the constructor's 4th argument; flag 0x100 sets (0, 8, 1, 1) turned about the y axis
  sVector4 mSpawnPosition;            // mPosition as the constructor leaves it
  cOrderUnit* mpSignedUp[7];           // the unit of each army that signed up with the pickup
  u8 pad_154[4];
  cEffectEmitter mEmitter;
  f32 mDespawnTime;                   // game time + mpBase->mDespawnTimeOut
  f32 mActiveEffectTime;              // game time + mpBase->mActiveEffectStartTime
  s32 mCurrentEffect;
  f32 mSpinRate;                        // 1.0f (8.0f with flag 0x100)
  u8 mNetIndex;                         // 0xFF; sends the pickup to the net when it is not 0xFF
  u8 mCoinIndex;                      // a gold coin (ePickupType 5) takes the next number of a counter; 0xFF otherwise
  u8 pad_18A[2];
  f32 mSpawnTime;
  f32 mFallDeadline;                        // with flag 0x10: mpBase->mFallTime + the game time
  cPickupReflected* mpReflected;      // set by cPickupReflected::onLevelLoaded
};

extern "C" {
cPickup* pickupCreate(const sPickupBase* base, const sVector4* position, int state);
f32 pickupFloatHeight(cPickup* pickup);
int pickupTakeNetIndex(cPickup* pickup);
void pickupAttachEmitter(cPickup* pickup);
void pickupClearEffect(cPickup* pickup, int effect);
void pickupClearSignUps(cPickup* pickup);
void pickupDespawn(cPickup* pickup);
void pickupHealUnit(cPickup* pickup, cUnit* unit);
void pickupOnRemoteTaken(u8 netIndex);
void pickupPlayHitSound(cPickup* pickup, cUnit* unit);
void pickupRemove(cPickup* pickup, u32 send);
void pickupResetTables();
void pickupSetEffect(cPickup* pickup, int effect);
void pickupSpawn(cPickup* pickup);
void pickupStopSound(cPickup* pickup);
void pickupTurn(cPickup* pickup);
void pickupUpdateFalling(cPickup* pickup);
void pickupUpdateHover(cPickup* pickup);
void pickupUpdateInWater(cPickup* pickup);
void pickupUpdateLanding(cPickup* pickup);
void pickupUpdateSignUps(cPickup* pickup);
cPickup* pickupSpawnRemoteDrop(u8 netIndex, u8 baseIndex, const sVector4* position, const sVector4* velocity, int toss);  // game call with two 4-float blocks
}

#endif
